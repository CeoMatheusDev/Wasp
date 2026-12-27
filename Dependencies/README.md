# Third-party dependencies

This directory contains the SDKs and libraries vendored by Wasp. Each dependency is pinned to a versioned directory so that source, headers, and build configuration remain reproducible and easy to audit.

## Dependency catalog

| Dependency | Version | Responsibility | Wasp integration notes |
| --- | ---: | --- | --- |
| [Dear ImGui](ImGui-1.92.7/WASP.md) | 1.92.7 | Immediate-mode editor and tooling UI | Premake static library |
| [NVIDIA PhysX](PhysX-5.9.1/WASP.md) | 5.9.1 | Physics simulation | Premake static library (CPU only, `premake/PhysX`); linked by `WpPhysics` |
| [SDL3](SDL3-3.2.30/WASP.md) | 3.2.30 | Windowing, input, audio devices, Vulkan surfaces | Premake static library (`premake/SDL3`) |
| [Vulkan-Headers](Vulkan-Headers-1.4.372/WASP.md) | 1.4.372 | Vulkan API headers and registry | Header-only; required by the rendering backend |
| [Vulkan-Loader](Vulkan-Loader-1.4.372/WASP.md) | 1.4.372 | Vulkan runtime dispatch | Premake shared library (`premake/VulkanLoader`); output copied next to the apps at build time |
| [Assimp](assimp-6.0.4/WASP.md) | 6.0.4 | 3D asset import | Premake static library |
| [FreeType](freetype-2.14.3/WASP.md) | 2.14.3 | Font loading and glyph rasterization | Premake static library |
| [glslang](glslang-16.7.0/WASP.md) | 16.7.0 | GLSL/ESSL compilation and SPIR-V generation | Premake static library (`premake/glslang`); Vulkan shader pipeline |
| [Lua](lua-5.4.7/WASP.md) | 5.4.7 | Current embedded scripting runtime | Temporary current runtime; planned replacement after Vulkan/SDL3 |
| [sol2](sol-3.5.0/WASP.md) | 3.5.0 | C++ bindings for Lua | Header-only; must match the selected Lua runtime ABI |
| [SoLoud](soloud-2020.02/WASP.md) | 2020.02 | Audio playback and mixing | Premake static library |
| [stb_image](stb_image-2.26/WASP.md) | 2.26 | Raster image decoding | Header-only |
| [TinyXML-2](tinyxml2-7.0.1/WASP.md) | 7.0.1 | XML parsing and serialization | Premake static library |
| [Tracy](tracy-0.11.1/WASP.md) | 0.11.1 | Runtime profiling and instrumentation | Premake client project |

## Implementation priority

Wasp's implementation work is deliberately ordered so that the platform and graphics foundation is completed before the scripting runtime migration.

### Priority 1 — Vulkan and SDL3

Treat Vulkan and SDL3 as one foundational milestone. SDL3 owns the desktop platform boundary (window creation, events, input, and Vulkan surface creation); Vulkan owns GPU selection, logical-device and queue setup, swapchain management, synchronization, resource lifetime, and rendering.

Implementation work should proceed through these areas:

1. **Platform bootstrap:** initialize SDL3, create and destroy windows, process events, handle resize/minimize/restore, and expose the SDL-required Vulkan instance extensions.
2. **Vulkan bootstrap:** create the instance, enable validation in development builds, create SDL-backed surfaces, select a compatible physical device, and create the logical device and queues.
3. **Presentation:** implement swapchain creation/recreation, image acquisition, presentation, and explicit synchronization with correct handling of out-of-date or suboptimal swapchains.
4. **GPU resource layer:** define ownership and lifetime rules for buffers, images, memory allocations, views, samplers, descriptors, and shader modules.
5. **Frame execution:** establish command-buffer recording, frame-in-flight management, barriers, and deterministic resource retirement.
6. **Renderer integration:** connect the existing rendering abstractions and shader/material pipeline to Vulkan; validate the editor and standalone game paths.
7. **Platform validation:** verify startup, resizing, presentation, input, shutdown, and device-loss/error paths on each supported desktop platform. Use Vulkan validation layers and GPU captures during development.

Do not treat vendoring Vulkan-Headers, Vulkan-Loader, or SDL3 as completion of this milestone. The engine integration, dependency build/link configuration, runtime deployment, and validation must all work.

**Exit criteria:** the editor and standalone runtime can create an SDL3 window, initialize Vulkan, render and present frames, respond correctly to window/input events, resize safely, and shut down without validation errors in the supported configurations.

### Priority 2 — LuaJIT

Begin the scripting runtime migration only after the Vulkan/SDL3 milestone is stable. LuaJIT is the intended sole scripting runtime; this is a replacement of the current Lua 5.4 runtime, not a dual-runtime design.

The migration must include:

- Pin and vendor a specific LuaJIT 2.1 upstream revision, preserving its license and upstream notices.
- Remove the Lua 5.4 source dependency and all Lua 5.4-specific build references.
- Configure the build consistently for each supported compiler, platform, architecture, and configuration.
- Keep LuaJIT headers, library, compile definitions, and runtime ABI aligned across all Wasp targets.
- Integrate sol2 against LuaJIT's supported API/ABI; do not mix Lua 5.4 headers or libraries with LuaJIT.
- Keep JIT and FFI enabled in supported builds; do not disable them through build flags without a documented technical reason.
- Validate garbage collection, script loading/reloading, error propagation, C++ bindings, and runtime shutdown.
- Benchmark script execution, C++/Lua calls, allocations, and garbage-collection behavior in representative engine workloads.

LuaJIT is based primarily on the Lua 5.1 API/ABI, so Lua 5.4 compatibility must not be assumed. Audit scripts and bindings for API differences as part of the migration.

**Exit criteria:** Wasp builds and runs with LuaJIT as its only embedded Lua runtime; sol2 bindings and existing engine scripting features pass validation; JIT/FFI are available; and performance measurements are recorded.

## Documentation conventions

Every dependency's `WASP.md` follows the same structure:

1. **Package information** — pinned version, upstream project, and local path.
2. **Purpose** — the capability provided by the dependency.
3. **Integration with Wasp** — how the engine currently consumes the package.
4. **Integration guidelines** — compatibility, build, ABI, and runtime considerations.
5. **Upstream documentation** — authoritative references for the full API and build system.
6. **Licensing** — preservation and redistribution requirements.

Upstream files such as `README.md`, `LICENSE*`, `CONTRIBUTING.md`, `CHANGELOG.md`, and nested documentation are retained as supplied unless a Wasp-specific correction is explicitly documented. The `WASP.md` files supplement upstream documentation; they do not replace it.

## Build and maintenance policy

- Treat each dependency update as a compatibility change. Record the exact upstream tag or commit.
- Keep headers, binaries, generated code, and compile-time configuration from compatible revisions.
- Do not assume that vendored source automatically produces linkable binaries.
- Keep platform, architecture, compiler, runtime, and build-configuration settings consistent between Wasp and each SDK.
- Validate relevant engine targets and runtime behavior after changing a dependency.
- Preserve upstream licenses, copyright notices, and third-party attribution.
- Follow the implementation priorities above; do not begin the LuaJIT migration ahead of the Vulkan/SDL3 foundation unless the project priorities are explicitly revised.

SDL3, Vulkan-Loader, glslang, and PhysX are compiled from the vendored sources by Premake projects under `premake/` — building the workspace is the only build step they need (`Scripts/Linux/CheckPremakePaths.py` guards their Premake include/file paths against drift when a dependency is updated). Project generation alone still does not prove runtime deployment: a Vulkan ICD/driver on the target machine, and the system X11/XCB development headers on Linux build machines, remain external prerequisites. Consult each dependency's integration notes before building or packaging Wasp.

### Premake build tool

Premake is a build tool, not a linked dependency, but the project files expect **Premake 5** (`>= 5.0.0-beta2`). The repository ships binaries under `premake5/bin` (`premake5` for Linux and `premake5.exe` for Windows), currently **5.0.0-beta7**; they are convenience copies and may not run on older glibc versions. Both generation scripts accept `PREMAKE5_BIN` to point at another executable and report the required version when no usable binary is found. `./gen_proj.sh gmake` additionally normalises the generated Makefiles (`Scripts/Linux/NormalizeMakefiles.py`) so regeneration does not produce ordering-only diffs.

## License policy

Each dependency remains governed by its own license and third-party notices. Wasp's project license does not supersede the licenses of vendored components. Review the license files inside each dependency before redistributing source or binaries.
