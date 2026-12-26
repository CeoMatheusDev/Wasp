# sol2

> Wasp integration notes for the vendored sol2 source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `3.5.0` |
| Upstream | [https://github.com/ThePhD/sol2](https://github.com/ThePhD/sol2) |
| Local directory | `Dependencies/sol-3.5.0/` |

## Purpose

Header-only C++ binding library that exposes Lua functionality through a modern C++ API.

## Integration with Wasp

Header-only integration. Public headers are provided under `include/`; the Lua runtime itself is supplied separately by `lua-5.4.7/`.

## Integration guidelines

- Compile sol2 against the same Lua headers and runtime version used by Wasp.
- Keep compiler standard and feature configuration consistent across sol2 and its consuming C++ targets.
- Treat exception policy, Lua stack ownership, object lifetime, and usertype registration as part of the binding contract.

## Upstream documentation

See the upstream documentation for supported Lua versions, configuration macros, and binding semantics. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
