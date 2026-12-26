# Lua

> Wasp integration notes for the vendored Lua source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `5.4.7` |
| Upstream | [https://www.lua.org/](https://www.lua.org/) |
| Local directory | `Dependencies/lua-5.4.7/` |

## Purpose

Embeddable scripting language runtime for application-defined and engine scripting.

## Integration with Wasp

Wasp provides a Premake static-library project. Public headers are under `include/` and the Lua implementation is under `src/`.

## Integration guidelines

- Compile the runtime and Wasp bindings with a consistent Lua version and ABI configuration.
- Keep the public Lua headers and linked runtime library from this same vendored release.
- Review allocator hooks, panic handling, stack discipline, and state lifetime when changing the engine integration.

## Upstream documentation

Use the upstream Lua reference manual and source distribution documentation for language semantics, C API contracts, and build details. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
