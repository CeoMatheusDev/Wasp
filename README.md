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
> WaspEngine is a community fork of [Overload](https://github.com/Overload-Technologies/Overload). This fork is rebranded and its rendering/windowing stack is being migrated from OpenGL/GLFW to Vulkan/SDL3. The editor application is branded **Wasp**. Original authorship and third-party notices remain applicable; see [LICENSE](LICENSE) and the notices shipped with each dependency.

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
- Keyboard, mouse, gamepad and touch input with named actions: one game verb ("Jump") bound to keys, mouse buttons and controller buttons or sticks at the same time, loadable from `Data/User/Input.ini`; touch fingers are polled by id through `InputManager`.
- Physically based rendering (PBR), image-based lighting, reflection probes, shadows, anisotropic filtering, and post-processing.
- Linear HDR pipeline: every render target is 32-bit float and the frame is converted to display values exactly once (tone mapping, or the gamma encode fallback), so highlights survive into bloom and the tone mapper instead of being clipped.
- Component-based actors and hierarchical scenes.
- Lua scripting through sol2 (LuaJIT migration is planned after the Vulkan/SDL3 milestone).
- Asset database with persistent GUID metadata and dependency tracking.
- Prefab assets with instance overrides and synchronization.
- PhysX-based rigid-body physics and character controllers.
- SoLoud-based audio.
- Editor with asset browser, inspector, hierarchy, material tools, profiling panels, and build reporting.
- Plugin system: runtime-loaded plugin libraries (core) with an in-editor plugin manager to load, unload, and enable them.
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
| `Samples` | Reference code, such as the sample plugin |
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
- Premake 5 (`>= 5.0.0-beta2`; the binary under `Dependencies/premake5/bin` is `5.0.0-beta7`) to regenerate the projects. Set `PREMAKE5_BIN` to use a different executable.
- Python 3 on Linux (optional) to normalise the generated Makefiles; without it, `./gen_proj.sh gmake` still works but leaves reordering-only diffs behind.

**Build integration status:** SDL3, Vulkan-Loader, glslang, and PhysX are built as workspace projects by the Premake glue in `premake/SDL3`, `premake/VulkanLoader`, `premake/glslang`, and `premake/PhysX` (included from the root `premake5.lua`); no separate CMake or install step is required for them. The vendored Premake binary is `Dependencies/premake5/bin/premake5` (5.0.0-beta7; needs GLIBC 2.38 or newer on Linux — set `PREMAKE5_BIN` to use another executable). An ICD/driver for the target GPU is still a runtime prerequisite. See [Dependencies/README.md](Dependencies/README.md) for the current boundaries.

### Linux

The checked-in entry points are:

```bash
git clone https://github.com/CeoMatheusDev/Wasp.git
cd Wasp
./gen_proj.sh gmake
make config=debug_x64 -j"$(nproc)"
```

The Linux Premake configuration selects Clang. Install Clang, GNU Make, Vulkan development files, and Zenity before building.

#### Linux system packages

SDL3 and the Vulkan headers need the X11 (and XCB) development headers at compile time, even when the editor ends up running through XWayland: SDL's Vulkan surface code defines `VK_USE_PLATFORM_XCB_KHR` for its X11 driver, so `xcb/xcb.h` is required as well. Missing packages show up as `SDL_x11dyn.h: No such file or directory`, a missing `X11/extensions/Xext.h`, or `xcb/xcb.h: No such file or directory`:

```bash
# Fedora
sudo dnf install clang make vulkan-loader-devel vulkan-tools zenity python3 \
    libXext-devel libXrandr-devel libXi-devel libXcursor-devel \
    libXfixes-devel libXScrnSaver-devel libXtst-devel libxcb-devel

# Debian / Ubuntu
sudo apt install clang make libvulkan-dev vulkan-tools zenity python3 \
    libxext-dev libxrandr-dev libxi-dev libxcursor-dev \
    libxfixes-dev libxss-dev libxtst-dev libxcb1-dev
```

#### Compiler shims

The Premake configuration requires a real Clang toolchain. Expect link failures when `CC`/`CXX` resolve to a wrapper that injects its own instrumentation (for example a `clang` shim that forwards to `zig cc`, which adds UBSan runtime references to C objects and then fails to link with `undefined reference to __ubsan_handle_*`). Point the build at the system compiler instead:

```bash
make config=debug_x64 -j"$(nproc)" CC=/usr/bin/clang CXX=/usr/bin/clang++
```

#### Generated Makefiles

`./gen_proj.sh gmake` regenerates the tracked Makefiles and then runs `Scripts/Linux/NormalizeMakefiles.py`, which sorts the generated file lists and per-file rules so repeated generation produces no ordering-only diffs. Run the script on its own to fix a checkout whose Makefiles were regenerated with a different filesystem order:

```bash
python3 Scripts/Linux/NormalizeMakefiles.py
```

After updating a vendored dependency, also check that every include path referenced by the Premake projects and generated Makefiles still exists (SDK directories move between releases):

```bash
python3 Scripts/Linux/CheckPremakePaths.py
```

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

## Known limitations

### Linux display server

The SDL3 build used by the repository disables native Wayland and KMSDRM on purpose. On a Wayland session the editor therefore runs through XWayland; a native Wayland backend is not supported yet. If the editor cannot create a surface, start it from an X11 session or an XWayland-enabled terminal.

### Controllers

The joystick HIDAPI backend (`SDL_JOYSTICK_HIDAPI`) is disabled in the generated SDL build configuration (the HIDAPI library itself is enabled), so gamepads are read through SDL's platform drivers: `SDL_JOYSTICK_LINUX` (evdev) on Linux and XInput/DirectInput/RAWINPUT/WGI on Windows. Controllers that SDL knows in its gamepad database work, but the features that only the HIDAPI drivers provide (vendor-specific reports, some LED/gyro paths, and pads that need a HIDAPI driver to be recognised) are not available yet. Re-enabling that backend requires the hidapi sources and their build-time headers; it is tracked in [the bug and limitation list](Docs/ListaDeBugs.txt).

### Plugins

Plugin libraries are loaded into the host process and are only supported on Linux for now: the
editor exports its own symbols (`-rdynamic`) so a plugin resolves the engine symbols when the
library is loaded, which Windows would require an engine DLL (or exported symbols) for. See
[Plugins](Docs/Plugins.md) for the ABI, the plugin folder, and the editor plugin manager.

### Editor runtime layout

The editor resolves `Data/`, `Config/`, `Builder/`, and `Tools/` relative to the working directory, which `WpEditor` sets from the executable path at startup. Launch the binary that sits next to those folders (`Build/<config>/Wasp`), or run it from a directory that contains `Data/`, otherwise engine resources (fonts, shaders, layouts) will not be found.

## Documentation

- [Implementation roadmap](Docs/ImplementationRoadmap.md)
- [Runtime and editor systems](Docs/RuntimeSystems.md)
- [Plugins](Docs/Plugins.md)
- [Rendering](Docs/Rendering.md)
- [Third-party dependencies](Dependencies/README.md)
- [Contribution guidelines](CONTRIBUTING.md)
- [Code of conduct](CODE_OF_CONDUCT.md)

## Contributing

Bug reports, fixes, documentation improvements, and feature proposals are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) before submitting changes.

## License

WaspEngine is distributed under the MIT License. Third-party components retain their own licenses and copyright notices. Consult [LICENSE](LICENSE) and the license files within each dependency directory before redistributing source or binary packages.
