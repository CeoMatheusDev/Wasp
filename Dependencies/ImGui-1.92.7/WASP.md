# Dear ImGui

> Wasp integration notes for the vendored Dear ImGui source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `1.92.7` |
| Upstream | [https://github.com/ocornut/imgui](https://github.com/ocornut/imgui) |
| Local directory | `Dependencies/ImGui-1.92.7/` |

## Purpose

Immediate-mode graphical user interface library used to implement editor and in-engine tooling interfaces.

## Integration with Wasp

The repository defines Dear ImGui as a Premake static-library project. Its public headers are under `include/` and implementation sources are under `src/`.

## Integration guidelines

- Keep the core library and backend implementations version-aligned.
- Compile only the platform and renderer backends required by the Wasp editor; avoid compiling the same backend through multiple targets.
- Treat changes to `ImGuiIO`, draw data, texture handling, and backend interfaces as integration-sensitive.

## Upstream documentation

The upstream repository and its examples are the canonical references for API usage and backend integration. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
