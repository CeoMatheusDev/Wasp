# Third-party dependencies

This directory contains the SDKs and libraries vendored by Wasp. Each dependency is pinned to a versioned directory so that source, headers, and build configuration remain reproducible and easy to audit.

## Dependency catalog

| Dependency | Version | Responsibility | Wasp integration notes |
| --- | ---: | --- | --- |
| [Dear ImGui](ImGui-1.92.7/WASP.md) | 1.92.7 | Immediate-mode editor and tooling UI | Premake static library |
| [NVIDIA PhysX](PhysX-5.9.1/WASP.md) | 5.9.1 | Physics simulation | Separately built SDK; linked by `WpPhysics` |
| [SDL3](SDL3-3.2.30/WASP.md) | 3.2.30 | Windowing, input, audio devices, Vulkan surfaces | Separately built SDK |
| [Vulkan-Headers](Vulkan-Headers-1.4.372/WASP.md) | 1.4.372 | Vulkan API headers and registry | Header-only |
| [Vulkan-Loader](Vulkan-Loader-1.4.372/WASP.md) | 1.4.372 | Vulkan runtime dispatch | Separately built or system-provided loader |
| [Assimp](assimp-6.0.4/WASP.md) | 6.0.4 | 3D asset import | Premake static library |
| [FreeType](freetype-2.14.3/WASP.md) | 2.14.3 | Font loading and glyph rasterization | Premake static library |
| [glslang](glslang-16.7.0/WASP.md) | 16.7.0 | GLSL/ESSL compilation and SPIR-V generation | Separately built component |
| [Lua](lua-5.4.7/WASP.md) | 5.4.7 | Embedded scripting runtime | Premake static library |
| [sol2](sol-3.5.0/WASP.md) | 3.5.0 | C++ bindings for Lua | Header-only |
| [SoLoud](soloud-2020.02/WASP.md) | 2020.02 | Audio playback and mixing | Premake static library |
| [stb_image](stb_image-2.26/WASP.md) | 2.26 | Raster image decoding | Header-only |
| [TinyXML-2](tinyxml2-7.0.1/WASP.md) | 7.0.1 | XML parsing and serialization | Premake static library |
| [Tracy](tracy-0.11.1/WASP.md) | 0.11.1 | Runtime profiling and instrumentation | Premake client project |

## Documentation conventions

Every dependency's `WASP.md` follows the same structure:

1. **Package information** — pinned version, upstream project, and local path.
2. **Purpose** — the capability provided by the dependency.
3. **Integration with Wasp** — how the engine currently consumes the package.
4. **Integration guidelines** — compatibility, build, ABI, and runtime considerations.
5. **Upstream documentation** — authoritative references for the full API and build system.
6. **Licensing** — preservation and redistribution requirements.

Upstream files such as `README.md`, `LICENSE*`, `CONTRIBUTING.md`, `CHANGELOG.md`, and nested documentation are retained as supplied unless a Wasp-specific correction is explicitly documented. The `WASP.md` files supplement upstream documentation; they do not replace it.

## Build and maintenance policy

- Treat each dependency update as a compatibility change. Record the exact upstream tag or commit.
- Keep headers, binaries, generated code, and compile-time configuration from compatible revisions.
- Do not assume that vendored source automatically produces linkable binaries.
- Keep platform, architecture, compiler, runtime, and build-configuration settings consistent between Wasp and each SDK.
- Validate relevant engine targets and runtime behavior after changing a dependency.
- Preserve upstream licenses, copyright notices, and third-party attribution.

Premake project generation only creates build projects. It does not prove that separately built SDKs or runtime components are installed, linked, or deployable. Consult each dependency's integration notes before building or packaging Wasp.

## License policy

Each dependency remains governed by its own license and third-party notices. Wasp's project license does not supersede the licenses of vendored components. Review the license files inside each dependency before redistributing source or binaries.
