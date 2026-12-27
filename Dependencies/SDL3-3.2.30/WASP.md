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

SDL3 is vendored as source and compiled in-workspace as a static library by `premake/SDL3/premake5.lua`, which compiles the C sources directly (upstream CMake is not used) against the generated build-configuration headers in `premake/SDL3/linux` / `premake/SDL3/windows`. The enabled drivers are X11 (dlopen) + dummy/offscreen video and dummy audio; Wayland, KMSDRM, and HIDAPI stay disabled to avoid extra development headers (see the root README's Linux package list, which also covers the XCB headers SDL's Vulkan surface code needs).

## Integration guidelines

- SDL3 is built by the workspace Premake project for the same platform/configuration as Wasp; no separate SDL build or install step is required.
- Keep SDL headers and the linked SDL binary from the same release (both come from this vendored tree), and keep the two generated-configuration copies (`SDL_build_config.h`, `SDL_revision.h`, bare and under `SDL3/`) in `premake/SDL3/<platform>` identical.
- For Vulkan presentation, use SDL's Vulkan integration APIs and ensure the platform-specific Vulkan loader is available at runtime.
- Use the upstream installation guide for supported CMake options and platform prerequisites.

## Upstream documentation

The upstream `README.md`, `INSTALL.md`, `docs/`, and `examples/` are the canonical documentation. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
