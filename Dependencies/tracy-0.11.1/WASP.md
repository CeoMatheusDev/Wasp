# Tracy Profiler

> Wasp integration notes for the vendored Tracy Profiler source tree.

## Package information

| Field | Value |
| --- | --- |
| Version | `0.11.1` |
| Upstream | [https://github.com/wolfpld/tracy](https://github.com/wolfpld/tracy) |
| Local directory | `Dependencies/tracy-0.11.1/` |

## Purpose

Low-overhead profiling and instrumentation framework for CPU zones, frame timing, locks, memory, and other runtime events.

## Integration with Wasp

Wasp provides a Premake project for the Tracy client integration. The vendored source includes the client implementation and supporting directories.

## Integration guidelines

- Ensure the client instrumentation configuration matches the Tracy profiler application version used during analysis.
- Keep profiling instrumentation controlled by the intended build configuration; avoid unintentionally enabling it in production builds.
- Use profiling results from representative workloads and account for instrumentation overhead when interpreting measurements.

## Upstream documentation

The upstream documentation describes client integration, instrumentation macros, build options, and profiler usage. This document records Wasp-specific integration context; upstream documentation remains authoritative for the library API and its full build system.

## Licensing

The dependency is distributed under its upstream license. Preserve all upstream copyright notices, license texts, and third-party notices when modifying or redistributing this directory. Review the license files included in this directory before distribution; the Wasp project license does not replace third-party terms.

---

*Maintained as part of the Wasp repository. Update this document whenever the vendored version, build model, or engine integration changes.*
