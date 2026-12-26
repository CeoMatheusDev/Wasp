# Open Asset Import Library (Assimp)

> Wasp integration notes for the vendored Open Asset Import Library (Assimp) source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `6.0.4` |
| Upstream | [https://github.com/assimp/assimp](https://github.com/assimp/assimp) |
| Local directory | `Dependencies/assimp-6.0.4/` |

## Purpose

Asset-import library for loading 3D model formats into a common scene representation.

## Integration with Wasp

Wasp provides a Premake static-library project for Assimp. Public headers are located in `include/`; implementation code is in `code/`.

## Integration guidelines

- Keep importer features and compile definitions consistent between the Assimp library and consuming Wasp targets.
- When changing enabled importers or exporters, review the corresponding transitive dependencies under `contrib/`.
- Validate representative assets after upgrades; format support and post-processing behavior can change between releases.

## Upstream documentation

Consult upstream documentation and release notes for supported formats, importer options, and build configuration. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
