# FreeType

> Wasp integration notes for the vendored FreeType source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `2.14.3` |
| Upstream | [https://gitlab.freedesktop.org/freetype/freetype](https://gitlab.freedesktop.org/freetype/freetype) |
| Local directory | `Dependencies/freetype-2.14.3/` |

## Purpose

Font engine used to load font files and rasterize glyphs for text rendering.

## Integration with Wasp

Wasp provides a Premake static-library project. Public headers are in `include/` and implementation modules are in `src/`.

## Integration guidelines

- Keep FreeType configuration consistent with the features and font formats required by Wasp.
- Review optional modules and their compile-time configuration when changing the build.
- Test font loading, glyph metrics, kerning, and rasterization across the font files used by the engine.

## Upstream documentation

Use upstream documentation and the included license file for supported formats, configuration, and redistribution requirements. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
