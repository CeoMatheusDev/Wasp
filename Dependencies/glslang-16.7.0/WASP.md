# glslang

> Wasp integration notes for the vendored glslang source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `16.7.0` |
| Upstream | [https://github.com/KhronosGroup/glslang](https://github.com/KhronosGroup/glslang) |
| Local directory | `Dependencies/glslang-16.7.0/` |

## Purpose

Khronos reference compiler front end for GLSL and ESSL, with SPIR-V generation support.

## Integration with Wasp

The source is vendored for shader-toolchain integration and built in-workspace as a static library by `premake/glslang/premake5.lua`, using the generated `glslang/build_info.h` in `premake/glslang/include`. `WpRendering::Graphics::ShaderProgram` compiles the engine's GLSL sources to SPIR-V at runtime (Vulkan 1.2 / SPIR-V 1.5) with this library, so no external shader compiler needs to be installed.

## Integration guidelines

- glslang is built by the workspace Premake project with `ENABLE_OPT=0` (no SPIRV-Tools dependency; `SPIRV/SpvTools.cpp` is excluded) and without `ENABLE_HLSL`; keep those settings when updating the vendored tree.
- Keep glslang, SPIR-V headers, and any SPIR-V tools used in validation mutually compatible.
- Vendoring the source alone does not make the library available to the engine; the `premake/glslang` project must remain part of the workspace build (it is included from the root `premake5.lua`).

## Upstream documentation

The upstream `README.md`, `known_good.json`, `gtests/`, and release notes document build options, interfaces, and tested dependency revisions. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
