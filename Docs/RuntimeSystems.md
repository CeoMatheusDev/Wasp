# Runtime and editor systems

This document describes the runtime and editor systems implemented primarily in `WpCore` and `WpEditor`. The runtime is designed to operate without depending on the editor application.

## 1. Actors and components

`WpCore::ECS::Actor` is the entity type used by the scene system. A scene owns actors; actors own components and child actors.

- **Identity:** actors carry a 64-bit GUID. Serialized scenes, prefabs, and asset references use stable identifiers rather than object addresses or display names. The scene resolves GUIDs through an index (`FindActorByGUID` is O(1) instead of a scan per lookup, which matters now that prefab batches resolve every actor they created).
  - The index is rebuilt lazily when the scene changes (an actor was added or removed) or when **any** GUID was reassigned: `Actor::SetGUID` bumps a global generation counter, and the scene compares it with the one it built its index with. GUIDs are not immutable — deserialization and duplication assign them after the actor exists — so an index that relied on create/remove notifications alone would go stale on every scene load and every clone.
  - A GUID is optional as an identity: GUID `0` is never indexed, and duplicated GUIDs (a hand-edited scene) resolve to the first actor, with one warning, because the rest of the engine assumes they are unique.
  - `FindActorByID` is still a scan. IDs are reassigned by deserialization too, so indexing them needs the same generation trick, and the only hot path that uses them is the parenting pass of a scene load.
- **Hierarchy:** parenting operations guard against cycles. An actor cannot become a child of itself or one of its descendants.
- **Destruction:** destruction can be marked and collected at a controlled point in the scene lifecycle. This avoids invalidating objects in the middle of an update or traversal.
- **Lifecycle:** components expose callbacks such as `OnAwake`, `OnEnable`, `OnDisable`, `OnDestroy`, `OnUpdate`, and `OnFixedUpdate`.
- **Serialization:** components are serialized by type and reconstructed through `ComponentRegistry`, which associates component names with factories and editor metadata.
- **Duplication:** scene-level actor duplication copies the actor's components and hierarchy and preserves applicable prefab relationship data.

### Lifecycle guarantees

The lifecycle is driven by the owner actor through five transitions on `AComponent` (`NotifyAwaked`, `NotifyEnabled`, `NotifyStarted`, `NotifyDisabled`, `NotifyDestroyed`) and every step is idempotent, so no callback can run twice because two code paths reached it at the same time:

- `OnAwake` and `OnStart` run **at most once** per component, ever. Re-enabling a component (or `Scene::Play` calling the actor-level triple on an actor that was already started) cannot fire `OnStart` again, which is what made a script restart on every editor toggle.
- `OnEnable`/`OnDisable` are paired: `OnEnable` runs on every transition into the enabled state, `OnDisable` only if the component was live. `OnDestroy` runs once, after the matching `OnDisable`.
- A component that was never awaked (the editor, before play mode) never receives `OnDestroy`: it has nothing to release.

Removal is part of the lifecycle, not a deletion: `Actor::RemoveComponent` runs `OnDisable` and `OnDestroy` on the component before it leaves the actor, then fires `ComponentRemovedEvent` while the component is still valid (the scene uses that to drop it from its fast-access lists) and only then releases it. The typed `RemoveComponent<T>()` uses the same path, and both refuse to remove the `CTransform` (the anchor of the actor).

### Dispatch safety

Every lifecycle and per-frame callback is dispatched over a list that stays valid while callbacks run:

- Components are dispatched by index, taking a `shared_ptr` copy before each call, and lifecycle callbacks use a snapshot of the list. A callback is free to add or remove components — previously that reallocated the vector under a `std::for_each` iterator (undefined behaviour, and the callback could be invoked on a freed component).
- Behaviours are dispatched in `m_behavioursOrder` (the same order used by serialization) instead of the hash order of the map, and through a list returned by value, so a behaviour that adds or removes a behaviour cannot invalidate the iteration.

Structural changes requested from inside a callback are **deferred**, not applied: `Actor::RemoveComponent` and `Actor::RemoveBehaviour` queue the request while a dispatch is running and the queue is applied when the outermost dispatch of that actor ends (`DispatchScope` raises and lowers the depth, `FlushPendingChanges` applies). Until then the component or behaviour stops receiving callbacks (`AComponent::IsPendingRemoval`, filtered out of both the per-frame and the lifecycle dispatches) but stays alive, so a script can remove a component and keep a valid reference to it for the rest of the callback. Calls made outside a dispatch — the inspector, the scene loader, the editor — are applied immediately, as before. Behaviour removals are queued by name, so the same removal requested twice in one frame only runs once.

**Additions follow the same rule.** A component or behaviour added during a dispatch is in the actor immediately (`GetComponent` finds it, the caller keeps its reference) but it only enters its lifecycle, `OnAwake → OnEnable → OnStart`, when the outermost dispatch ends. The per-frame dispatches skip anything that has not awaked yet, so a component can never receive `OnUpdate` before its `OnAwake`, and it cannot re-enter the actor from inside the loop that is creating it. A component created and removed inside the same callback never enters the lifecycle at all: no `OnAwake`, no `OnDestroy`, nothing to release.

**Scene batches are keyed by GUID.** `Scene::BeginBatchActorCreation`/`EndBatchActorCreation` (used when instantiating a prefab) collect the created actors and start them in the same three passes as `Scene::Play`. The list stores GUIDs and is resolved when the batch closes, because a lifecycle callback run at the end of the batch is allowed to destroy one of the actors created by it; a stored reference would dangle. `InstantiatePrefab` resolves its root the same way, and returns `nullptr` if the root no longer exists.

### Behaviour naming

A behaviour name is the path of its script, and the script engine keeps its own registry keyed by it: renaming a behaviour rebuilds the instance so the new script is compiled and the old one released. The rename now refuses an empty or already taken name (it used to destroy one of the two behaviours and leave the order list with the name twice) and preserves the position in the order list.

### Serialized state

Each serialized component carries an `enabled` flag next to its type, so a component disabled in the editor stays disabled after a save/load round trip (scenes written before the flag existed keep the component enabled). Component data itself is still serialized by the component, through `ComponentRegistry`.

### Hierarchy

`Actor::SetParent` and `Actor::DetachFromParent` are the only supported ways to change the hierarchy: they update both sides of the link (the parent's children list and the child's parent pointer and ID) and fire `AttachEvent(root, parent)` / `DetachEvent(child)`.

- **Cycles are refused.** Parenting an actor to itself or to one of its own descendants logs an error and leaves the hierarchy untouched. Every recursive walk in the engine (`ForEachChildRecursive`, destruction, transform propagation) assumes a tree, and a cycle would hang it. The check also protects scene loading, where parents are re-linked after all actors exist.
- **Re-parenting to the current parent is a no-op.** It must not fire the events again nor move the actor to the end of the parent's children, which would silently reorder the hierarchy on a drag-and-drop that changed nothing.
- **The detach event means "lost a parent".** `DetachFromParent` on an actor that has none does nothing and fires nothing, so listeners do not see phantom detaches (the destructor of every root actor used to produce one).
- **Reparenting keeps the actor's local transform**, not its world transform: the actor lands where its local position says inside the new parent. Prefab instantiation and actor creation rely on that (a child created with an identity local transform stays at its parent's origin). Use the transform explicitly when an editor drag-and-drop should preserve the world placement.
- **`GetParentID()` reads the live parent** and falls back to the stored value only when there is none. The stored ID is therefore just what the file said; it cannot go stale when an ID is reassigned after the attach (clone, editor duplication).
- **Read children through `GetChildren()` const or `GetChildrenCount()`.** The mutable overload still exists for the editor, but inserting or dropping entries there desynchronizes the two sides of the link that `SetParent`/`DetachFromParent` maintain.

### Play state

A scene knows whether it is running, and that state belongs to the scene rather than to the host that drives it.

- `Scene::Play()` wakes every live actor and runs `OnAwake`/`OnEnable`/`OnStart` on the active ones. Calling it twice does nothing.
- `Scene::Pause()` / `Resume()` / `IsPaused()` freeze the per frame dispatches: `Update`, `FixedUpdate` and `LateUpdate` return immediately while paused, so callbacks, physics and audio stay in the same state whichever host is running the frame. A frame-by-frame editor step resumes the scene for exactly the frame it simulates.
- `Scene::Stop()` leaves play mode without deleting anything: every live actor is disabled (`OnDisable`) and put back to sleep, so the scene content is what it was before `Play()`. `OnAwake`/`OnStart` are once per component *instance*, so playing the same scene again re-runs the `OnEnable`/`OnDisable` pair but not Awake/Start — that is why the editor restores the authored state by reloading its own snapshot instead of relying on `Stop`.
- The dispatches also refuse to run when the scene was never played, so a tool that just builds a scene cannot tick it by accident.

### Destruction

There is a single destruction route, and it is deferred.

- `Scene::DestroyActor(actor)` (and `Actor::MarkAsDestroy`, which it calls) only marks the actor and its whole subtree. Nothing is deallocated, so it is safe from inside a component or behaviour callback and from inside a loop over `GetActors()`.
- The marked actor stops receiving per frame callbacks immediately: `Scene::Update`, `FixedUpdate` and `LateUpdate` skip actors whose `IsAlive()` is false. It is still in the scene until the end of the frame, so a caller can tell "on its way out" (`!IsAlive()`) from "gone".
- `Scene::CollectGarbages` is the only place that deletes actors. `SceneManager::Update` calls it once per frame for both the editor and the game — that shared point is what makes `Actor:Destroy()` from a Lua script work in a built game, not only in the editor, which used to be the only loop collecting garbage.
- Collection unlinks the doomed actors from the scene **before** deleting any of them, so a listener of `DestroyedEvent` cannot find a half-destroyed actor by name, tag, ID or GUID, and a destructor is free to create actors (a respawn) without touching the vector being collected.
- `Scene::DestroyActorImmediate(actor)` exists for teardown paths that cannot wait for the end of the frame. It is not a shortcut for gameplay code: deleting an actor inside a loop over the scene invalidates the loop, and deleting it from inside one of its own callbacks deletes the object whose method is running.
- `OnDisable`/`OnDestroy`, `DestroyedEvent` and the release of the components all run at collection time, in that order, through the same idempotent lifecycle as everything else.

### Ownership

Actors are owned by the scene (`Scene::CreateActor`, `Scene::DestroyActor`, `Scene::CollectGarbages`, `Scene::~Scene`), children included. An actor never deletes its children: it detaches them, so a destroyed parent leaves its children in the scene with no dangling parent pointer.

When extending the component system, register new component types through the component registry and ensure serialization and lifecycle behavior are covered by tests.

## 2. Asset database

`WpCore::AssetSystem::AssetDatabase` assigns stable GUIDs to project and engine assets and tracks asset dependencies.

- Per-asset metadata is stored alongside the source asset in a `.meta` file.
- The database cache is stored in `.wpassetdb`.
- Refresh scans configured project and engine asset roots, creates missing metadata, and updates asset records.
- Queries expose asset metadata, resource paths, types, dependencies, dependents, and dependency closures.
- Validation reports unresolved references, duplicate GUIDs, orphaned metadata, and dependency cycles.
- Engine resources use the `:` resource-path prefix (for example, `:Textures/Cube.png`) to distinguish them from project assets.

The build pipeline uses asset validation before packaging. Changes to metadata formats or resource-path resolution must remain compatible with both editor and standalone runtime.

## 3. Prefabs

Prefabs are reusable actor hierarchies stored as `.wpprefab` assets.

A prefab asset contains a tree of prefab nodes, including component data and child nodes. An instantiated actor hierarchy records its prefab source and the GUID of the corresponding prefab node.

Instance changes are represented as overrides:

- `MODIFIED` — a property or component differs from the source prefab.
- `ADDED` — an instance contains a node or component not present in the source.
- `REMOVED` — a source node or component has been removed from the instance.

Prefab synchronization reconciles the live instance with the source asset, retaining valid overrides while creating new source nodes and removing obsolete nodes. Editor operations include saving an actor as a prefab, applying an instance to its source, reverting an instance, instantiating a prefab, and unpacking a prefab.

Changes to prefab serialization or synchronization should be tested against nested hierarchies, removed nodes, added components, and conflicting source/instance edits.

## 4. Editor architecture

The editor is composed of tools and panels coordinated by the editor core.

- `IEditorTool` defines the lifecycle and drawing interface for an editor tool.
- `EditorToolRegistry` owns registered tools, orders them, and forwards update/draw calls.
- `EditorEventBus` provides typed events to reduce direct dependencies between panels and tools.
- `CommandStack` provides undo/redo and supports merging compatible commands.
- `LayoutManager` manages editor docking layouts.
- `BuildTool` provides the editor-facing entry point to the project build pipeline and reports build results.

A tool should communicate through its host interfaces, events, and commands rather than holding unnecessary references to unrelated tools or panels.

## 5. Build pipeline

`WpCore::BuildSystem` packages a game project for the standalone runtime. The pipeline is composed of ordered build stages and can be invoked independently of the editor.

The documented stages are:

1. Validate build settings and the asset database.
2. Prepare the output directory and runtime data layout.
3. Stage project assets.
4. Stage engine assets.
5. Stage runtime binaries and apply the configured executable name.
6. Write a build manifest containing project and asset metadata.
7. Verify the resulting package.

A build report records stage status, timing, file/byte totals, and diagnostic messages. The runtime can read the manifest to resolve packaged assets by GUID.

The build pipeline is intended to be callable from automation or CI by constructing a `BuildSettings` and `BuildContext`, then running the default pipeline. Building the engine itself still depends on a functioning Premake/dependency setup; see [the dependency and build integration notes](../Dependencies/README.md).

## 6. Input

Input lives in `WpWindowing` and is split into three layers:

- **`Context::Device`** owns the SDL3 context. It initializes `SDL_INIT_VIDEO` plus `SDL_INIT_GAMEPAD` and pumps the event queue. Window events are dispatched to the window with the matching id; gamepad events are dispatched to the device, because gamepads are not window resources (a controller keeps working while the window is unfocused).
- **`Inputs::InputManager`** turns those events into per-frame state for one window: keys, mouse buttons and scroll, plus the gamepads it opens and tracks. Queries come in two flavors: the current state (`GetKeyState`, `GetGamepadButtonState`, `GetGamepadAxisValue`) and the transitions of the current frame (`IsKeyPressed`, `IsGamepadButtonPressed`, ...). `ClearEvents()` ends the frame: it forgets those transitions and invokes `FrameClearedEvent`.
- **Touch** is part of the window layer: `Device::PollEvents` resolves the window of `SDL_EVENT_FINGER_DOWN/MOTION/UP/CANCELED` from `event.tfinger.windowID` and `Window` re-emits them as `TouchDownEvent`, `TouchMotionEvent`, `TouchUpEvent` and `TouchCanceledEvent`, all carrying `Inputs::TouchFinger` (finger id, touch device, normalized `x`/`y`, `dx`/`dy` and pressure). Positions are kept normalized to the window exactly as SDL reports them - there is no pixel coordinate to convert, so a UI multiplies by the window or framebuffer size. `InputManager` tracks the active fingers and exposes `IsTouchAvailable`, `GetTouchDeviceCount`, `GetActiveTouchCount`, `GetActiveTouches`, `GetTouch(fingerId)`, `IsFingerPressed` and `IsFingerReleased`; a finger that is lifted or canceled leaves the active set, and a tap that starts and ends in the same frame appears in both transitions, like a very fast key press.
- **`Inputs::InputActionMap`** maps a named action to any number of `InputBinding`s (key, mouse button, gamepad button, gamepad axis with a direction and a dead zone). Game code asks for `IsActionDown("Jump")`, `GetActionValue("MoveForward")` and so on, so one action can be driven by the keyboard and by a controller at the same time.

Gamepads are hot-plugged: `Device::GamepadConnectedEvent`/`GamepadDisconnectedEvent` open and close the `Gamepad` wrappers, and the first controller plugged in becomes the one the single-gamepad API (`InputManager::GetGamepadButtonState`, `GetGamepadAxisValue`, `SetGamepadVibration`) reads. Use `GetGamepad(id)` to address a specific controller.

Actions are directional by construction: an analog stick is bound twice, once per direction (`LEFT_X` with direction `+1` for "MoveRight", `-1` for "MoveLeft"), so scripts never interpret raw axes. Axis bindings return 0..1, with the dead zone removed and the rest of the range rescaled; key, mouse and gamepad-button bindings return 0 or 1. The pressed/released transitions compare against the state captured by `FrameClearedEvent`, which makes them work for axis bindings too.

Scripts reach the same API through the Lua `Inputs` table:

```lua
Inputs.BindKeyAction("Jump", Key.SPACE)
Inputs.BindGamepadButtonAction("Jump", GamepadButton.SOUTH)
Inputs.BindGamepadAxisAction("MoveRight", GamepadAxis.LEFT_X, 1.0, 0.2)
Inputs.BindGamepadAxisAction("MoveLeft", GamepadAxis.LEFT_X, -1.0, 0.2)

if Inputs.GetActionPressed("Jump") then
    -- do something once per press
end

-- Touch: normalized 0..1, indexed 0..GetTouchCount()-1
for i = 0, Inputs.GetTouchCount() - 1 do
    local p = Inputs.GetTouchPos(i)
    Debug.Log("finger " .. i .. " at " .. p.X .. ", " .. p.Y)
end

Debug.Log("stick: " .. Inputs.GetActionValue("MoveRight"))
```

The map is created by the editor and game contexts and provided through the service locator (`ServiceLocator::Provide<InputActionMap>`); the Lua helpers degrade to "no action" when no map is provided. Default bindings are intentionally not hard-coded in the engine: each game (or editor tool) declares the actions it needs.

An action map can also live on disk. `Data/User/Input.ini` is read at startup by both contexts when it exists (`InputActionMap::LoadFromFile`) and copied into a build by the build pipeline; `SaveToFile` writes it back, which is what a settings screen or a mod would use. The format is one binding per line, so an action repeats once per binding and a diff only shows the lines that changed:

```ini
; WaspEngine input map - version 1
; <Action> = <Type>:<Name>[:<direction>:<threshold>]
Jump = Key:SPACE
Jump = GamepadButton:SOUTH
Fire = MouseButton:LEFT
MoveRight = GamepadAxis:LEFT_X:1:0.2
MoveLeft = GamepadAxis:LEFT_X:-1:0.2
```

Names come from `InputNames` (`EKey` without the `KEY_` prefix, `EGamepadButton`/`EGamepadAxis` as in the enum) and are matched case-insensitively; a numeric code is also accepted, and aliases are understood (`MouseButton:1` is `MouseButton:LEFT`). Direction and threshold only exist for `GamepadAxis`. Blank lines, `;` and `#` comments are ignored.

The parser is deliberately forgiving: a rejected line is reported (line number + reason) and skipped, so one typo does not leave the game without controls, and an unknown `Version` (a file from a newer build) makes the whole file ignored instead of half-loaded - the map built in code stays in place. `InputMapFormat` holds that logic with no SDL and no filesystem dependency, so it is testable without a window.

Known gaps in this layer: touch is not a binding source of `InputActionMap` (it is polled through `InputManager`, because an action bound to "a finger" would still have to choose which finger), and there is no editor UI for rebinding - the file has to be edited by hand or written from a script (`Inputs.SaveInputMap`).

## Engineering considerations

When changing these systems, prioritize these invariants:

- GUID uniqueness and stable identity across save/load cycles.
- No hierarchy cycles and no stale scene-index entries.
- Deferred destruction must not leave dangling component or actor references.
- Asset metadata and dependency graphs must remain deterministic.
- Prefab synchronization must preserve valid overrides and avoid duplicate nodes.
- Editor-only code must not leak into the standalone runtime dependency graph.
- Input state must be reset once per frame (`InputManager::ClearEvents`) so transitions never leak between frames.
- Build output must be reproducible and validated before distribution.

These are architectural contracts, not a substitute for implementation-level tests. Verify behavior against the current C++ sources whenever this document and the code disagree.
