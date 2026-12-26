# Dependencies

Third party code and the Premake projects that build it live here. Keep these
paths stable: the workspace and project files refer to them directly.

## Git submodules

These directories are pinned by the parent repository and are populated with
`git clone --recurse-submodules` or `git submodule update --init --recursive`.

| Directory | Purpose | Build project |
| --- | --- | --- |
| `PhysX/` | PhysX SDK for CPU physics | `PhysXProject/` |
| `SDL3/` | SDL3 windowing and input | `SDL3Project/` |
| `Vulkan-Headers/` | Vulkan API headers | Used by Vulkan loader and rendering |
| `Vulkan-Loader/` | Vulkan loader sources | `VulkanLoaderProject/` |
| `glslang/` | GLSL to SPIR-V compiler | `glslangProject/` |

## Bundled source libraries

| Directory | Purpose | Build project |
| --- | --- | --- |
| `ImGui/` | Immediate mode GUI | `ImGui/` |
| `assimp/` | 3D asset import | `assimp/` |
| `freetype/` | Font rasterization | `freetype/` |
| `lua/` | Lua scripting runtime | `lua/` |
| `soloud/` | Audio engine | `soloud/` |
| `tinyxml2/` | XML parsing and serialization | `tinyxml2/` |
| `tracy/` | Profiling | `tracy/` |

## Header-only and tools

| Directory | Purpose |
| --- | --- |
| `sol/` | Sol2 Lua bindings (header-only) |
| `stb_image/` | Image loading (header-only) |
| `premake5/` | Premake project generator used by the build scripts |

## Project glue

`SDL3Project/`, `VulkanLoaderProject/`, `glslangProject/`, and
`PhysXProject/` contain this engine's Premake definitions and platform build
configuration for their matching source dependencies. They are not upstream
vendor source trees.

## Build

From the repository root, initialize the submodules and build on Linux with:

```bash
git submodule update --init --recursive
./Scripts/Linux/Build.sh debug
```
