# Simple DirectMedia Layer (SDL)

> Wasp integration notes for the vendored Simple DirectMedia Layer (SDL) source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `3.2.30` |
| Upstream | [https://github.com/libsdl-org/SDL](https://github.com/libsdl-org/SDL) |
| Local directory | `Dependencies/SDL3-3.2.30/` |

## Purpose

Cross-platform platform layer for window creation, input, audio-device access, and Vulkan surface integration.

## Integration with Wasp

SDL3 is vendored as source. The root dependency inventory classifies it as a separately built SDK rather than a generated Premake project.

## Integration guidelines

- Build SDL3 for the target platform and configuration before linking Wasp targets that consume it.
- Keep SDL headers and the linked SDL binary from the same release.
- For Vulkan presentation, use SDL's Vulkan integration APIs and ensure the platform-specific Vulkan loader is available at runtime.
- Use the upstream installation guide for supported CMake options and platform prerequisites.

## Upstream documentation

The upstream `README.md`, `INSTALL.md`, `docs/`, and `examples/` are the canonical documentation. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
