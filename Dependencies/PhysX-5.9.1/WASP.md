# NVIDIA PhysX SDK

> Wasp integration notes for the vendored NVIDIA PhysX SDK source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `5.9.1` |
| Upstream | [https://github.com/NVIDIA-Omniverse/PhysX](https://github.com/NVIDIA-Omniverse/PhysX) |
| Local directory | `Dependencies/PhysX-5.9.1/` |

## Purpose

Multi-platform physics SDK used by the `WpPhysics` module for simulation and collision functionality.

## Integration with Wasp

The complete core SDK source is vendored directly in this directory. Wasp consumes public headers from `include/` and `source/common/include/`; the CPU-only SDK is compiled in-workspace as a single static library by `premake/PhysX/premake5.lua` (GPU/CUDA and vehicle sources excluded, PVD/OmniPVD disabled) and linked by `WpPhysics`. No separate SDK build or install step is required.

## Integration guidelines

- The Premake project builds the SDK for the same target platform, architecture, compiler toolchain, and configuration as the rest of the workspace; no manual SDK staging is needed.
- When updating the vendored SDK, re-check `premake/PhysX/premake5.lua`: include directories move between PhysX releases (5.9.1 uses `include/foundation/unix` and `source/task/src`, for example), and `Scripts/Linux/CheckPremakePaths.py` flags stale paths.
- The SDK's project-generation scripts may download binary packages through NVIDIA Packman; review platform documentation before invoking them.
- Optional Blast, Flow, Omniverse extensions, and `wpphysx` integrations are intentionally excluded from this vendored copy.

## Upstream documentation

Use the upstream `README.md`, `CHANGELOG.md`, `documentation/`, and `buildtools/` for SDK-specific build and API guidance. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
