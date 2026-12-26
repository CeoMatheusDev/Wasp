# Third-party dependencies

This directory contains the third-party source code used by WaspEngine. Most dependencies are checked into this repository as ordinary tracked files. There is no root `.gitmodules` manifest in the current repository snapshot, so do not assume that `git clone --recurse-submodules` initializes these directories.

The root Premake workspace references a mixture of dependency directories and generated Premake project glue. Keep this inventory synchronized with `premake5.lua` and the individual dependency project files.

## Dependency inventory

| Directory | Purpose | Integration status |
| --- | --- | --- |
| `ImGui/` | Editor UI | Premake project in the dependency directory |
| `PhysX/` | Rigid-body physics and character controllers | Vendor source; workspace expects additional project glue |
| `SDL3/` | Windowing, input, and Vulkan surface integration | Vendor source; workspace expects additional project glue |
| `Vulkan-Headers/` | Vulkan API headers and registry | Header dependency |
| `Vulkan-Loader/` | Vulkan loader | Vendor source; workspace expects additional project glue |
| `glslang/` | GLSL to SPIR-V compilation | Vendor source; workspace expects additional project glue |
| `assimp/` | 3D model import | Premake project in the dependency directory |
| `freetype/` | Font rasterization | Premake project in the dependency directory |
| `lua/` | Lua scripting runtime | Premake project in the dependency directory |
| `sol/` | sol2 Lua/C++ bindings | Header-only integration |
| `soloud/` | Audio playback and mixing | Premake project in the dependency directory |
| `stb_image/` | Image decoding | Header-only integration |
| `tinyxml2/` | XML parsing and serialization | Premake project in the dependency directory |
| `tracy/` | Profiling and memory instrumentation | Premake project in the dependency directory |

The exact source revision should be read from each checked-in dependency. For example, the SDL headers identify themselves as SDL 3.2.30, and the PhysX source tree contains `physx/version.txt`. Do not infer every dependency version from the engine's `VERSION.txt`.

## Build integration status

The root `premake5.lua` currently includes generated project paths under `premake/` for SDL3, Vulkan-Loader, glslang, and PhysX. Those generated project definitions are not present in the tracked tree. The Linux project-generation script also invokes `Dependencies/premake5/bin/premake5`, but that executable is not tracked.

The presence of vendor source code is therefore not sufficient to guarantee a clean build. Before describing the build as reproducible, the repository needs a documented way to obtain Premake and generate or maintain the missing project glue for every supported platform.

## Updating a dependency

Treat vendor updates as compatibility changes, not simple file replacements.

1. Identify the upstream project and exact release tag or commit.
2. Review upstream changelogs and license changes.
3. Record the upstream URL, tag/commit, and local patches.
4. Check for API, compiler, build-option, and transitive-dependency changes.
5. Update the corresponding Premake integration and include/link settings.
6. Build all supported configurations and platforms.
7. Run engine tests and validate representative projects, assets, shaders, audio, and physics scenes.
8. Preserve upstream copyright and license files.

Avoid combining unrelated vendor updates in one change. Pinning each dependency to a known upstream revision is preferable to tracking moving branches.

## License notices

Each vendored project retains its own license. WaspEngine's MIT license does not replace or override third-party licenses. Review the license files in each dependency directory before distributing source or binary packages.
