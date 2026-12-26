# Vulkan-Headers

> Wasp integration notes for the vendored Vulkan-Headers source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `1.4.372` |
| Upstream | [https://github.com/KhronosGroup/Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers) |
| Local directory | `Dependencies/Vulkan-Headers-1.4.372/` |

## Purpose

C and C++ API declarations, platform definitions, and registry data for the Vulkan API.

## Integration with Wasp

Header-only dependency. Wasp includes the headers directly from this directory; no separate library link step is required for the headers themselves.

## Integration guidelines

- Keep the headers compatible with the Vulkan loader and SDK components used by the build.
- Do not edit generated registry headers manually; follow Khronos' documented generation workflow when an update is required.
- The presence of headers does not provide a Vulkan implementation or installable client driver.

## Upstream documentation

See upstream `README.md`, `CONTRIBUTING.md`, and `BUILD.md` for provenance and generation details. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
