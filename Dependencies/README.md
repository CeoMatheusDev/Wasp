# Third-party dependencies

All vendored SDKs and libraries are resolved from the repository-local `Dependencies/` directory. Premake paths are rooted at `%{wks.location}/Dependencies/`; no machine-specific home-directory paths are required.

## Dependency inventory

| Directory | Purpose | Integration |
| --- | --- | --- |
| `ImGui-1.92.7/` | Editor UI | Premake static library |
| `PhysX-5.9.1/` | Rigid-body physics and character controllers | Vendored SDK source; built separately |
| `SDL3-3.2.30/` | Windowing, input, and Vulkan surface integration | Vendored SDK source; built separately |
| `Vulkan-Headers-1.4.372/` | Vulkan API headers and registry | Header-only include path |
| `Vulkan-Loader-1.4.372/` | Vulkan loader | Vendored source; built separately or supplied by the system |
| `glslang-16.7.0/` | GLSL to SPIR-V compilation | Vendored source; built separately |
| `assimp-6.0.4/` | 3D model import | Premake static library |
| `freetype-2.14.3/` | Font rasterization | Premake static library |
| `lua-5.4.7/` | Lua scripting runtime | Premake static library |
| `sol-3.5.0/` | sol2 Lua/C++ bindings | Header-only integration |
| `soloud-2020.02/` | Audio playback and mixing | Premake static library |
| `stb_image-2.26/` | Image decoding | Header-only integration |
| `tinyxml2-7.0.1/` | XML parsing and serialization | Premake static library |
| `tracy-0.11.1/` | Profiling and memory instrumentation | Premake static library |

## Premake workspace

The root `premake5.lua` includes only project definitions that actually exist in the repository. References to generated `premake/*Project` glue projects (SDL, PhysX, Vulkan Loader, and glslang) have been removed. Include directories now point directly into `Dependencies/`, including SDL3, Vulkan-Headers, glslang, PhysX, Assimp, FreeType, and Tracy.

Removing those generated project references does not build or link the SDKs automatically. SDL3, PhysX, Vulkan-Loader, and glslang still need their own supported build/install step, and the resulting libraries must be linked by the relevant engine targets. In particular, `WpPhysics` still declares the PhysX link dependency. Do not treat a successful Premake project generation as proof that all third-party binaries are available.

The Premake executable itself is a separate build-tool prerequisite; the generation scripts currently expect it at `Dependencies/premake5/bin/`.

## Updating a dependency

Treat vendor updates as compatibility changes, not simple file replacements.

1. Identify the upstream project and exact release tag or commit.
2. Review upstream changelogs and license changes.
3. Record the upstream URL, tag/commit, and local patches.
4. Check API, compiler, build-option, and transitive-dependency changes.
5. Update include and link settings in the owning Premake project.
6. Build all supported configurations and platforms.
7. Run engine tests and validate representative projects, assets, shaders, audio, and physics scenes.
8. Preserve upstream copyright and license files.

Avoid combining unrelated vendor updates. Pin each dependency to a known upstream revision.

## License notices

Each vendored project retains its own license. WaspEngine's MIT license does not replace or override third-party licenses. Review the license files in each dependency directory before redistributing source or binary packages.
