# Vulkan Loader

> Wasp integration notes for the vendored Vulkan Loader source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `1.4.372` |
| Upstream | [https://github.com/KhronosGroup/Vulkan-Loader](https://github.com/KhronosGroup/Vulkan-Loader) |
| Local directory | `Dependencies/Vulkan-Loader-1.4.372/` |

## Purpose

Runtime dispatch layer between Vulkan applications, installable client drivers (ICDs), and optional Vulkan layers.

## Integration with Wasp

The loader source is vendored and built in-workspace as a shared library by `premake/VulkanLoader/premake5.lua` (prototypes enabled, as in the upstream CMake build), producing `libvulkan.so.1` on Linux / `vulkan-1.dll` on Windows. The editor/game project post-build steps copy it next to the executables, so engine and SDL resolve Vulkan entry points through the same loader instance. A system loader can still be used instead, but then the deployed copy must not shadow it unintentionally.

## Integration guidelines

- Keep loader and header versions aligned with the Vulkan API level targeted by Wasp.
- On systems with a Vulkan loader supplied by the operating system or SDK, verify which loader is selected at runtime.
- ICD discovery and Vulkan layer configuration are runtime deployment concerns, not solved by compiling the engine.

## Upstream documentation

Use upstream `README.md`, `BUILD.md`, `docs/LoaderInterfaceArchitecture.md`, and `tests/` for build and architecture details. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
