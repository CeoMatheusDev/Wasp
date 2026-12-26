# Runtime and editor systems

This document describes the runtime and editor systems implemented primarily in `WpCore` and `WpEditor`. The runtime is designed to operate without depending on the editor application.

## 1. Actors and components

`WpCore::ECS::Actor` is the entity type used by the scene system. A scene owns actors; actors own components and child actors.

- **Identity:** actors carry a 64-bit GUID. Serialized scenes, prefabs, and asset references use stable identifiers rather than object addresses or display names. The scene maintains a GUID lookup index.
- **Hierarchy:** parenting operations guard against cycles. An actor cannot become a child of itself or one of its descendants.
- **Destruction:** destruction can be marked and collected at a controlled point in the scene lifecycle. This avoids invalidating objects in the middle of an update or traversal.
- **Lifecycle:** components expose callbacks such as `OnAwake`, `OnEnable`, `OnDisable`, `OnDestroy`, `OnUpdate`, and `OnFixedUpdate`.
- **Serialization:** components are serialized by type and reconstructed through `ComponentRegistry`, which associates component names with factories and editor metadata.
- **Duplication:** scene-level actor duplication copies the actor's components and hierarchy and preserves applicable prefab relationship data.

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

## Engineering considerations

When changing these systems, prioritize these invariants:

- GUID uniqueness and stable identity across save/load cycles.
- No hierarchy cycles and no stale scene-index entries.
- Deferred destruction must not leave dangling component or actor references.
- Asset metadata and dependency graphs must remain deterministic.
- Prefab synchronization must preserve valid overrides and avoid duplicate nodes.
- Editor-only code must not leak into the standalone runtime dependency graph.
- Build output must be reproducible and validated before distribution.

These are architectural contracts, not a substitute for implementation-level tests. Verify behavior against the current C++ sources whenever this document and the code disagree.
