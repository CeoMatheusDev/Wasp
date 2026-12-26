# SoLoud

> Wasp integration notes for the vendored SoLoud source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `2020.02` |
| Upstream | [https://github.com/jarikomppa/soloud](https://github.com/jarikomppa/soloud) |
| Local directory | `Dependencies/soloud-2020.02/` |

## Purpose

Lightweight cross-platform audio engine providing sound playback, mixing, and audio-source abstractions.

## Integration with Wasp

Wasp provides a Premake static-library project. Public headers are in `include/` and implementation sources are in `src/`.

## Integration guidelines

- Enable only the audio backends and codecs required by the target platforms.
- Keep SoLoud's compile-time backend configuration consistent between the library and the application.
- Validate device initialization, voice lifecycle, streaming sources, and shutdown behavior on each supported platform.

## Upstream documentation

Consult the upstream repository for backend configuration, supported audio sources, and platform-specific build instructions. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
