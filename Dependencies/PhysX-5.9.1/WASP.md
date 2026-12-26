# PhysX SDK vendored by Wasp

This directory contains the NVIDIA PhysX 5.9.1 SDK source used by Wasp's
`WpPhysics` module.

The upstream SDK files are stored directly in this directory. Wasp consumes
public headers from:

- `Dependencies/PhysX-5.9.1/include`
- `Dependencies/PhysX-5.9.1/source/common/include`

The `WpPhysics` Premake project links against the separately built PhysX
library. Build the SDK for the target platform/configuration and make its
library available to the Wasp linker before building the engine.

Only the core SDK is vendored here. Optional NVIDIA projects and integrations
that Wasp does not depend on (Blast, Flow, Omniverse extensions, and the
Python/USD-oriented wpphysx package) are intentionally excluded.

See the upstream `README.md`, `CHANGELOG.md`, and `buildtools/` for SDK
documentation and build instructions.
