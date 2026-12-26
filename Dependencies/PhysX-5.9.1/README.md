# PhysX SDK

This directory contains the NVIDIA PhysX SDK source used by Wasp's `WpPhysics`
module.

## Layout

- `physx/` — core PhysX SDK, including public headers, runtime source,
  build tools, snippets, and documentation.
- `LICENSE.md` — upstream NVIDIA license for the vendored SDK.

Wasp currently consumes headers from:

- `Dependencies/PhysX/physx/include`
- `Dependencies/PhysX/physx/source/common/include`

The `WpPhysics` Premake project links against the PhysX library. Build the SDK
for the target platform/configuration and make its library available to the
Wasp linker before building the engine.

Only the core SDK is vendored here. Optional NVIDIA projects and integrations
that Wasp does not depend on (Blast, Flow, Omniverse extensions, and the
Python/USD-oriented wpphysx package) are intentionally excluded.

For upstream build instructions and SDK details, see
[`physx/README.md`](physx/README.md) and the files under `physx/buildtools/`.
