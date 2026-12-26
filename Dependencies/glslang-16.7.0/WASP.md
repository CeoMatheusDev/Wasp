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

The source is vendored for shader-toolchain integration. The root dependency inventory identifies glslang as a separately built component; it is not a generated Premake glue project.

## Integration guidelines

- Build glslang with options compatible with the shader stages and target environments used by Wasp.
- Keep glslang, SPIR-V headers, and any SPIR-V tools used in validation mutually compatible.
- Do not assume that vendoring the source makes the compiler executable or libraries available to the engine; complete the upstream build and link/deployment steps.

## Upstream documentation

The upstream `README.md`, `known_good.json`, `gtests/`, and release notes document build options, interfaces, and tested dependency revisions. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
