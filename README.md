<p align="center">
  <img src="Resources/Engine/Textures/WaspEngine.png" alt="WaspEngine" />
</p>

<h1 align="center">WaspEngine</h1>
<p align="center">An open-source 3D game engine written in C++20, with Lua scripting and a Vulkan-based renderer.</p>
<p align="center">
  <a href="https://github.com/CeoMatheusDev/Wasp">Repository</a> ·
  <a href="https://github.com/CeoMatheusDev/Wasp/issues">Issues</a> ·
  <a href="https://github.com/CeoMatheusDev/Wasp/pulls">Pull requests</a> ·
  <a href="CONTRIBUTING.md">Contributing</a>
</p>

> [!IMPORTANT]
> WaspEngine is a community fork of [Wperload](https://github.com/Wperload-Technologies/Wperload). This fork is rebranded and its rendering/windowing stack is being migrated from OpenGL/GLFW to Vulkan/SDL3. The editor application is branded **Wasp**. Original authorship and third-party notices remain applicable; see [LICENSE](LICENSE) and the notices shipped with each dependency.

## Overview

WaspEngine is a modular 3D game engine written in modern C++ (C++20). It provides an editor, a standalone game runtime, a component-based scene model, asset management, prefabs, physics, audio, and a scripting system.

The project is under active development. APIs, project formats, build configuration, and platform support may change. Treat the current source tree as authoritative when documentation and implementation disagree.

## Implementation priorities

Development is intentionally sequenced to establish the graphics and platform foundation before changing the scripting runtime:

1. **Vulkan + SDL3 first:** complete the window, event, input, Vulkan surface, device, swapchain, synchronization, resource, and rendering paths. Validate the editor and standalone runtime on the supported desktop platforms.
2. **LuaJIT second:** after the Vulkan/SDL3 foundation is stable, replace the current Lua 5.4 runtime with LuaJIT 2.1 and integrate it consistently with sol2, the build system, and the engine's scripting layer.

See the [implementation roadmap](Docs/ImplementationRoadmap.md) for scope, sequencing, and completion criteria. This is a development priority, not a claim that every listed subsystem is already complete.

## Features

- C++20 SDK split into reusable libraries.
- Vulkan rendering and SDL3 window/input integration (active implementation priorities).
- Physically based rendering (PBR), image-based lighting, reflection probes, shadows, and post-processing.
- Component-based actors and hierarchical scenes.
- Lua scripting through sol2 (LuaJIT migration is planned after the Vulkan/SDL3 milestone).
- Asset database with persistent GUID metadata and dependency tracking.
- Prefab assets with instance overrides and synchronization.
- PhysX-based rigid-body physics and character controllers.
- SoLoud-based audio.
- Editor with asset browser, inspector, hierarchy, material tools, profiling panels, and build reporting.
- Project build pipeline for packaging a game runtime and its assets.

## Repository layout

| Path | Description |
| --- | --- |
| `Sources/WpCore` | Runtime systems: ECS, scenes, assets, prefabs, scripting, and build pipeline |
| `Sources/WpRendering` | Rendering abstractions and renderer |
| `Sources/WpWindowing` | SDL3 windows, input, and dialogs |
| `Sources/WpPhysics` | PhysX integration |
| `Sources/WpAudio` | Audio engine integration |
| `Sources/WpMaths` | Math primitives and transformations |
| `Sources/WpTools` | Filesystem, events, time, and utilities |
| `Sources/WpDebug` | Logging and assertions |
| `Sources/WpUI` | Widget-oriented UI built on Dear ImGui |
| `Sources/WpEditor` | Wasp editor application |
| `Sources/WpGame` | Standalone game runtime |
| `Resources` | Engine resources, shaders, and editor assets |
| `Dependencies` | Vendored third-party source code |
| `Docs` | Architecture, implementation roadmap, and rendering documentation |

## Architecture

The SDK is composed of nine libraries:

- **WpDebug** — logging and assertions.
- **WpTools** — filesystem utilities, events, clocks, serialization support, and common utilities.
- **WpMaths** — vectors, matrices, quaternions, and transforms.
- **WpAudio** — audio integration built around SoLoud.
- **WpPhysics** — physics integration built around NVIDIA PhysX.
- **WpRendering** — rendering infrastructure built around Vulkan.
- **WpWindowing** — windows and input built around SDL3.
- **WpUI** — widget-oriented UI built around Dear ImGui.
- **WpCore** — actors/components, scenes, scripting, resources, asset database, prefabs, and build pipeline.

Two applications use the SDK:

- **WpEditor** — the Wasp editor.
- **WpGame** — the runtime executable used by packaged games.

See [Runtime and editor systems](Docs/RuntimeSystems.md), [Rendering](Docs/Rendering.md), and [Dependencies](Dependencies/README.md) for more detail.

## Dependencies

The project vendors third-party source code under `Dependencies/`. Major dependencies include SDL3, Vulkan-Headers, Vulkan-Loader, glslang, Assimp, NVIDIA PhysX, SoLoud, Lua, sol2, Dear ImGui, FreeType, tinyxml2, Tracy, and stb_image.

The implementation order is Vulkan/SDL3 first and LuaJIT afterward; the current Lua 5.4 dependency remains in place until that later scripting migration is undertaken. See [Dependencies/README.md](Dependencies/README.md) for the source layout, provenance caveats, and update procedure. Do not update vendor snapshots independently without validating the engine's build integration and platform builds.

## Building

### Requirements

The project currently targets x86-64 desktop systems and uses these toolchain families:

- C++20 compiler: Clang on Linux (configured in Premake) or MSVC on Windows.
- GNU Make on Linux.
- Visual Studio 2022 on Windows.
- Vulkan SDK/runtime and a Vulkan 1.2-capable graphics driver.
- Git and the vendored dependencies.
- Zenity on Linux for editor file dialogs.

**Build integration status:** references to absent generated `premake/*Project` glue projects have been removed. Third-party source remains under `Dependencies/`, but SDL3, PhysX, Vulkan-Loader, and glslang still require their own build/install steps; removing generated Premake references does not produce their binaries. The Premake executable invoked by the generation scripts is also not vendored. See [Dependencies/README.md](Dependencies/README.md) for the current boundaries.

### Linux

The checked-in entry points are:

```bash
git clone https://github.com/CeoMatheusDev/Wasp.git
cd Wasp
./gen_proj.sh gmake
make config=debug_x64 -j"$(nproc)"
```

The Linux Premake configuration selects Clang. Install Clang, GNU Make, Vulkan development files, and Zenity before building.

### Windows

The checked-in entry points are:

```powershell
git clone https://github.com/CeoMatheusDev/Wasp.git
cd Wasp
.\gen_proj.bat vs2022
```

Open the generated solution in Visual Studio 2022 and select `Debug`, `Release`, or `Publish`.

> [!NOTE]
> These commands document the existing entry points; they are not a claim that a fresh checkout currently builds.

## Documentation

- [Implementation roadmap](Docs/ImplementationRoadmap.md)
- [Runtime and editor systems](Docs/RuntimeSystems.md)
- [Rendering](Docs/Rendering.md)
- [Third-party dependencies](Dependencies/README.md)
- [Contribution guidelines](CONTRIBUTING.md)
- [Code of conduct](CODE_OF_CONDUCT.md)

## Contributing

Bug reports, fixes, documentation improvements, and feature proposals are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) before submitting changes.

## License

WaspEngine is distributed under the MIT License. Third-party components retain their own licenses and copyright notices. Consult [LICENSE](LICENSE) and the license files within each dependency directory before redistributing source or binary packages.
