![WaspEngine](Resources/Engine/Textures/WaspEngine.png)

<p align="center">
  <a href="https://github.com/Wperload-Technologies/Wperload/releases">Releases</a> |
  <a href="#screenshots">Screenshots</a> |
  <a href="#features">Features</a> |
  <a href="https://github.com/Wperload-Technologies/Wperload/wiki">Wiki</a> |
  <a href="https://github.com/Wperload-Technologies/Wperload/blob/develop/CONTRIBUTING.md">Contributing</a>
<br/>
<br/>
<br/>
<a href="https://github.com/Wperload-Technologies/Wperload/releases"><img alt="platforms" src="https://img.shields.io/badge/platforms-Windows-blue?style=flat-square"/></a>
<a href="https://github.com/Wperload-Technologies/Wperload/releases"><img alt="release" src="https://img.shields.io/github/v/release/adriengivry/wperload?style=flat-square"/></a>
<a href="https://github.com/Wperload-Technologies/Wperload/tree/develop/Sources/Wperload"><img alt="size" src="https://img.shields.io/github/repo-size/adriengivry/wperload?style=flat-square"/></a>
<br/>
<a href="https://github.com/Wperload-Technologies/Wperload/issues"><img alt="issues" src="https://img.shields.io/github/issues-raw/adriengivry/wperload.svg?color=yellow&style=flat-square"/></a>
<a href="https://github.com/Wperload-Technologies/Wperload/pulls"><img alt="pulls" src="https://img.shields.io/github/issues-pr-raw/adriengivry/wperload?color=yellow&style=flat-square"/></a>
<br/>
<a href="https://github.com/Wperload-Technologies/Wperload/blob/develop/LICENSE"><img alt="license" src="https://img.shields.io/github/license/adriengivry/wperload?color=green&style=flat-square"/></a>
<a href="https://github.com/Wperload-Technologies/Wperload/releases"><img alt="downloads" src="https://img.shields.io/github/downloads/adriengivry/wperload/total?color=green&style=flat-square"></a>
<br/>
<br/>
<br/>
<a href="https://discord.gg/wqe775s"><img src="https://img.shields.io/discord/622075717659656195.svg?label=&logo=discord&logoColor=ffffff&color=7389D8&labelColor=6A7EC2" height=30></img></a>
</p>

> [!IMPORTANT]
> **WaspEngine is a community fork of the [Wperload](https://github.com/Wperload-Technologies/Wperload) engine, rebranded and migrated from GLFW/OpenGL to SDL3/Vulkan.** The editor application is branded **Wasp**.

# What's WaspEngine?
WaspEngine is a free, open-source 3D game engine made in C++ with Lua as its scripting language.

Originally created in 2019 by [Benjamin VIRANIN](https://github.com/BenjaminViranin), [Max BRUN](https://github.com/maxbrundev), and [Adrien GIVRY](https://github.com/adriengivry) as a graduation project, it has since evolved into an community-driven initiative supported by dozens of contributors.

WaspEngine pillars are:
- 🐣 **Ease of use** – Inspired by other commercial engines, so you feel right at home.
- 🧊 **Simplicity** – Minimalistic by design, avoiding unnecessary complexity.
- 💭 **Pragmatic Design** – Features are carefully considered and deeply integrated.
- 📄 **Documentation** – Scripting API and documented source-code.
- 🤝 **Community-Driven** – Welcoming contributions and feedback from all developers.
- ⚙️ **Modern C++20** – Leveraging the power and safety of up-to-date C++ features.

# Features
- Lua scripting
- Game editor
- Prefab system
- Physically-Based Rendering (PBR)
- Custom shaders support
- Windows game building
- Profiling tools
- Material editor
- Spatial audio
- Rigidbody physics
- Skeletal animation
- And many more to come...

Check out our [issues](https://github.com/Wperload-Technologies/Wperload/issues) and [pull requests](https://github.com/Wperload-Technologies/Wperload/pulls) to learn more about what's coming next!

# Documentation
- [Runtime & editor systems](Docs/RuntimeSystems.md): actors, assets, prefabs, editor tools and the build pipeline.
- [Rendering](Docs/Rendering.md): PBR lighting, shadows and reflections, and how to check shaders without a GPU.

Check-out WaspEngine's [documentation](https://github.com/Wperload-Technologies/Wperload/wiki) to find **sample projects**, **tutorials** & the **scripting API**!

# Getting Started

Before running WaspEngine, we highly recommend [downloading one of the sample projects](https://github.com/Wperload-Technologies/Wperload/wiki/Sample-Projects)!

## Pre-Built Binaries
In a rush? [Get the latest release](https://github.com/Wperload-Technologies/Wperload/releases)!

## Building From Sources
### Windows (MSVC)
```powershell
git clone --recurse-submodules https://github.com/CeoMatheusDev/Wperload
cd Wperload
.\gen_proj.bat vs2022 # generate project files for Visual Studio 2022
.\WaspEngine.sln # Open the solution in Visual Studio
```

> [!note]
> Officially supported actions for `gen_proj.bat` are: `vs2022` (default), `gmake`, `codelite`.<br/>
> Refer to [premake's website](https://premake.github.io/docs/Using-Premake) for more information.

### Linux (Clang)
```bash
git clone --recurse-submodules https://github.com/CeoMatheusDev/Wperload
cd Wperload
./gen_proj.sh gmake # generate project files for Makefile
make -j$(nproc) # build the project using all available CPU cores
```

> [!important]
> The editor requires `zenity` to be installed on Linux.

> [!note]
> Officially supported actions for `gen_proj.sh` are: `gmake` (default), `codelite`.<br/>
> Refer to [premake's website](https://premake.github.io/docs/Using-Premake) for more information.

# Architecture
WaspEngine is divided into 11 modules: 9 libraries (SDK), and 2 executables (Applications).

## WaspEngine SDK
The WaspEngine SDK is the core of the engine. It is a set of libraries used by our applications: `WpGame` and `WpEditor`.
We designed theses libraries with reusability in mind. They are highly modular and easy to extract from a game engine context.
- `WpDebug`: Logging and assertions.
- `WpTools`: Serialization, file system, platform, events, clock, and more.
- `WpMaths`: Vectors, matrices, quaternions, transforms.
- `WpAudio`: Audio engine, built around [SoLoud](https://github.com/jarikomppa/soloud).
- `WpPhysics`: Physics engine, built around [PhysX](https://github.com/NVIDIA-Omniverse/PhysX).
- `WpRendering`: Rendering engine, built around [Vulkan](https://github.com/KhronosGroup/Vulkan-Headers).
- `WpWindowing`: Handles inputs and windows using [SDL3](https://github.com/libsdl-org/SDL).
- `WpUI`: Widget-based UI, leveraging [ImGui](https://github.com/ocornut/imgui) under the hood.
- `WpCore`: Component-based scene system, scripting, resource management, asset database, prefab system and build pipeline.

The actor model, asset database, prefabs, editor architecture and build pipeline are documented in
[`Docs/RuntimeSystems.md`](Docs/RuntimeSystems.md).

## WaspEngine Applications
WaspEngine applications use the WaspEngine SDK to operate.
- `WpGame`: A data-driven executable for any game built with WaspEngine.
- `WpEditor` (branded **Wasp**): An editor for building your game.

![editor](https://github.com/user-attachments/assets/3e16c52f-1607-4c7b-a34b-c98348acdf70)

## Dependencies
WaspEngine depends on a few third-party libraries:
- [SDL3](https://github.com/libsdl-org/SDL) (Windowing and inputs)
- [Vulkan-Loader](https://github.com/KhronosGroup/Vulkan-Loader) + [Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers) (Rendering API)
- [glslang](https://github.com/KhronosGroup/glslang) (GLSL to SPIR-V shader compilation)
- [Assimp](https://github.com/assimp/assimp) (3D model loader)
- [PhysX](https://github.com/NVIDIA-Omniverse/PhysX) (Physics)
- [SoLoud](https://github.com/jarikomppa/soloud) (Audio)
- [Tinyxml2](https://github.com/leethomason/tinyxml2) (XML serializer)
- [Sol3](https://github.com/ThePhD/sol2) (Lua binding)
- [ImGui](https://github.com/ocornut/imgui) (GUI)
- [Premake5](https://github.com/premake/premake-core) (Project generation)

# Contributing
WaspEngine is open to contributions of all kinds. Feel free to open issues (feature requests or bug reports) or submit pull requests.

If you'd like to contribute, please refer to our [contribution guidelines](CONTRIBUTING.md).

# Minimum Requirements
| | |
|-|-|
| **RAM** | 1GB |
| **OS**  | Windows 7 & Linux |
| **GPU** | Graphics card supporting Vulkan 1.2 |
| **CPU** | x86_64 |

# Screenshots
![editor](https://github.com/user-attachments/assets/b1ab6300-774a-4733-a810-4cece269aef2)
![shading](https://github.com/user-attachments/assets/414c72e0-cea5-4710-8d5e-c8d03f56c00f)
![reflections](https://github.com/user-attachments/assets/2a54a9c4-1884-4271-ac77-1da57aa43a9b)
![pbr](https://github.com/user-attachments/assets/712d9b6e-4bf7-4cf7-ad23-01aeb1de9713)
![custom-shaders](https://github.com/user-attachments/assets/8cfed591-a565-45d2-aa4c-8e3926bdeea6)
![intel-sponza](https://github.com/user-attachments/assets/325fb0b5-54fc-4110-9011-5a51edcebf72)
![intel-sponza-2](https://github.com/user-attachments/assets/87acd196-09aa-4399-af71-f7ac6d1ee34f)
![intel-sponza-3](https://github.com/user-attachments/assets/28a8c112-d723-4e02-b790-a0b023dbc5c6)
