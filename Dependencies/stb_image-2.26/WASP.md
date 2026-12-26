# stb_image

> Wasp integration notes for the vendored stb_image source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `2.26` |
| Upstream | [https://github.com/nothings/stb](https://github.com/nothings/stb) |
| Local directory | `Dependencies/stb_image-2.26/` |

## Purpose

Single-header image decoder used to load common raster image formats.

## Integration with Wasp

Header-only integration. The public header is exposed under `include/`; the implementation is compiled by the consuming target according to the upstream single-header convention.

## Integration guidelines

- Define `STB_IMAGE_IMPLEMENTATION` in exactly one translation unit in the final program or library that owns the implementation.
- Do not define the implementation macro in a shared public header or in multiple translation units.
- Review image dimension limits, channel conversion, allocation ownership, and failure handling at the call site.

## Upstream documentation

The upstream `stb` repository documents supported formats, API behavior, and the single-header implementation model. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
