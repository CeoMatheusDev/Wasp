# Implementation roadmap

Wasp's next implementation milestones are ordered by dependency: complete the Vulkan and SDL3 platform/rendering foundation first, then migrate the embedded scripting runtime to LuaJIT.

This ordering is intentional. The editor and standalone runtime need a stable windowing, presentation, and rendering foundation before the scripting runtime is changed. Keep the current Lua 5.4 integration until the graphics/platform milestone is complete; do not introduce a temporary dual-runtime architecture.

## Milestone 1 — Vulkan + SDL3

SDL3 and Vulkan are a single foundational milestone with clearly separated responsibilities:

- **SDL3:** desktop window lifecycle, event pump, keyboard/mouse/controller input, resize and display events, and Vulkan surface creation.
- **Vulkan:** instance/device/queue initialization, swapchain and presentation, synchronization, command buffers, memory/resource management, descriptors, barriers, shader modules, and renderer execution.

### Work sequence

1. Establish SDL3 initialization and window lifecycle in the windowing layer. Ensure event handling and input state are deterministic and do not leak SDL types unnecessarily into unrelated engine modules.
2. Create the Vulkan instance using the extensions SDL3 reports for the active window system. Enable validation layers in development configurations when available.
3. Create the SDL Vulkan surface, select a physical device based on explicit requirements, and create the logical device and queues.
4. Implement swapchain creation, image acquisition, presentation, and recreation on resize or surface changes. Handle out-of-date and suboptimal results as normal lifecycle events.
5. Define explicit GPU ownership and lifetime rules for buffers, images, allocations, views, samplers, descriptors, and shader resources.
6. Implement frame synchronization and command recording, including frames in flight, barriers, and safe retirement of resources.
7. Connect shader compilation, material data, render passes/pipelines, and existing rendering abstractions to the Vulkan execution path.
8. Validate both WpEditor and WpGame, including startup, input, resize/minimize/restore, presentation, shutdown, and failure paths.

### Completion criteria

- SDL3 windows and event/input processing work on every supported desktop target.
- Vulkan initializes through SDL3-created surfaces and selects a compatible device/queue configuration.
- Swapchain recreation and frame synchronization are correct under resize and presentation changes.
- The renderer draws and presents frames in both the editor and standalone runtime.
- Development runs are clean under Vulkan validation for the exercised paths.
- Dependency build/link and runtime deployment steps are documented and reproducible.

Do not mark the milestone complete merely because the SDL3/Vulkan source trees or headers are present in `Dependencies/`.

## Milestone 2 — LuaJIT

Start this milestone after Milestone 1 meets its completion criteria.

LuaJIT 2.1 is the target runtime and is intended to replace Lua 5.4 completely. Wasp should not carry two embedded Lua runtimes.

### Work sequence

1. Select and record an exact upstream LuaJIT 2.1 commit. Vendor its source and preserve all upstream license and attribution files.
2. Remove the Lua 5.4 dependency and stale paths, project definitions, compile definitions, and documentation.
3. Integrate LuaJIT in Premake for each supported platform, architecture, and build configuration. Keep headers, library artifacts, and ABI consistent.
4. Configure sol2 for LuaJIT. Audit API assumptions because LuaJIT primarily implements the Lua 5.1 API/ABI; Lua 5.4 compatibility is not automatic.
5. Keep the JIT compiler and FFI enabled on supported targets. Do not introduce artificial feature restrictions.
6. Validate script loading, protected calls, errors, reload behavior, garbage collection, C++ usertypes/bindings, and engine shutdown.
7. Add benchmarks for interpreter/JIT execution, Lua-to-C++ and C++-to-Lua calls, allocation pressure, and garbage-collector behavior.

### Completion criteria

- LuaJIT is the only embedded Lua runtime in Wasp.
- No Lua 5.4 headers, libraries, build paths, or runtime assumptions remain.
- sol2 and all Wasp scripting bindings compile and operate against the same LuaJIT ABI.
- JIT and FFI are enabled where the target supports them.
- Runtime behavior and performance are validated with repeatable tests and benchmarks.

## Scope control

Until Milestone 1 is complete, prioritize issues that directly unblock SDL3 platform integration, Vulkan initialization/presentation, renderer execution, and editor/runtime validation. Defer the LuaJIT migration rather than splitting engineering effort across two foundational changes.

Track implementation status in code reviews and commits. This document defines the order and acceptance criteria; it does not imply that unfinished work is already implemented.
