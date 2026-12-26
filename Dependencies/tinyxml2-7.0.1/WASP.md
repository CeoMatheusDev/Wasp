# TinyXML-2

> Wasp integration notes for the vendored TinyXML-2 source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `7.0.1` |
| Upstream | [https://github.com/leethomason/tinyxml2](https://github.com/leethomason/tinyxml2) |
| Local directory | `Dependencies/tinyxml2-7.0.1/` |

## Purpose

Small C++ library for parsing, traversing, and serializing XML documents.

## Integration with Wasp

Wasp provides a Premake static-library project. Public headers are in `include/` and implementation sources are in `src/`.

## Integration guidelines

- Keep the TinyXML-2 header and compiled library from the same release.
- Handle parse errors explicitly and do not assume malformed or untrusted XML is valid.
- Preserve document and node lifetime rules when storing pointers or references into the parsed tree.

## Upstream documentation

Use the upstream repository for API documentation, release notes, and build guidance. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
