# Rendering

WaspEngine's rendering module is built around Vulkan. The engine's material and lighting shaders implement a physically based rendering workflow. This document summarizes the rendering behavior described by the current shader sources and engine integration; it is not a complete Vulkan backend specification.

## Shader organization

The built-in `Standard` shader is the default lit surface. Shared lighting code is organized under `Resources/Engine/Shaders/Lighting`:

| Shader include | Responsibility |
| --- | --- |
| `Light.wpfxh` | Light data, attenuation, and point/spot/directional contributions |
| `Shadow.wpfxh` | Shadow projection, bias, and filtering |
| `PBR.wpfxh` | Cook-Torrance BRDF and direct/ambient lighting |
| `IBL.wpfxh` | Reflection-probe sampling, irradiance, specular reflection, and refraction |

Shader files use the engine's `.wpfx` / `.wpfxh` format and resource include convention. Consult the shader loader and current resource tree when adding stages or shared includes.

## Lighting

The documented lighting implementation includes:

- **Distance attenuation:** point and spot lights use a constant/linear/quadratic attenuation model. The CPU computes an effective light range, and the shader applies a smooth range window so illumination fades to zero at the selected boundary.
- **Spot cones:** inner and outer cone cutoffs are ordered before evaluation. The penumbra uses smooth interpolation, with a fallback for degenerate cones.
- **Directional lights:** light directions are normalized before use.
- **BRDF guards:** the Cook-Torrance evaluation rejects light/view configurations below the surface to avoid invalid grazing-angle calculations. The Fresnel fifth-power term is evaluated with multiplications.
- **Ambient occlusion:** ambient volume lighting and image-based lighting apply occlusion in separate parts of the lighting calculation to avoid applying the same AO contribution twice.

## Shadows

The documented shadow path includes:

- A 16-tap Vogel-spiral PCF sampling pattern with per-pixel rotation.
- Receiver-plane depth bias in addition to normal-based bias.
- Fade near shadow-map borders and at the configured distance limit.
- Texel-grid snapping for camera-following directional-light shadows to reduce temporal shimmering.
- Early rejection of fragments outside the shadow volume.

Current limitation: the shadow pass supports a **single** shadow-casting directional light (`kMaxShadowMaps = 1` in `ShadowRenderPass`). Additional shadow-casting directional lights are skipped with a warning, and point/spot lights do not cast shadows at all (the shadow pass ignores them). Supporting more casters requires parallel/sequenced shadow-map rendering plus a second shadow slot in the material bindings.

The quality/performance trade-off depends on shadow-map resolution, tap count, filtering, and the number of shadow-casting lights. Profile representative scenes before changing these parameters.

## Reflections and transmission

The image-based lighting path includes specular occlusion based on ambient occlusion, validation of reflection/refraction directions, bounded environment BRDF approximation terms, and clamping of transmission values. Refracted environment samples are tinted by the material albedo to approximate absorption.

Reflection probes and environment sampling are separate from direct-light evaluation. When modifying this path, validate smooth and rough materials, grazing angles, total internal reflection, and overlapping probes.

## Tone mapping and post-processing

The built-in standard material path uses an ACES-fitted tone-mapping curve when the post-processing stack is not active. The post-processing tone-mapping effect exposes multiple operators, including Neutral, Reinhard, Reinhard-Jodie, Uncharted 2, and ACES.

The post-processing stack also contains effects such as auto exposure, bloom, and FXAA. Availability and defaults should be checked in the current editor/runtime implementation.

## Vulkan error handling

Vulkan calls that create or invoke GPU objects must not rely on `WPASSERT` alone: the macro only breaks into the debugger (Debug) or evaluates the condition and continues (Release), so a Release build would keep running with handles that were never created.

Critical operations therefore verify their `VkResult` through `WpRendering::Utils::VulkanResult::Check` (`Sources/WpRendering/include/WpRendering/Utils/VulkanResult.h`), which:

- logs the failing call, the `VkResult` name, and optional details in every configuration;
- still triggers the Debug assertion so failures are caught during development;
- returns `false`, which callers must honour by skipping the dependent work and leaving the affected handle invalid (`VK_NULL_HANDLE`), or by aborting the operation.

`Context::Driver` follows these rules:

- Instance, physical device, logical device, swapchain, frame synchronization, and descriptor creation are fatal during construction: the driver logs the failing call and throws, and the application entry point reports the error to the user.
- Recoverable failures at runtime (swapchain recreation, `vkQueueSubmit`) are logged; a missing swapchain is rebuilt on the next frame, while a failed submit latches the driver's internal failure flag and stops frame recording (the slot fence can no longer be waited on safely).
- Pipeline and render-pass creation failures are logged and return `VK_NULL_HANDLE`, so the dependent draw/pass is skipped and the invalid object is not cached.
- Resource-level creation failures (`Texture`, `Renderbuffer`, `ShaderProgram`) log the error and leave the resource invalid, so `IsValid()` reports the failure and binding is skipped.

Keep `WPASSERT` for logic preconditions (drawing outside a frame, missing descriptor, and similar programming errors).

## Validation and profiling

A shader change should be checked at several levels:

1. Confirm all engine shader includes resolve.
2. Compile affected shader stages with the same compiler path used by the engine.
3. Run the editor or runtime with Vulkan validation enabled where available.
4. Inspect representative materials, lights, shadows, probes, and post-processing settings.
5. Capture a GPU frame and profile affected passes before claiming a performance improvement.

Run `python3 Tests/Shaders/check_shaders.py` to verify that every `#include` in the engine/editor shader sources resolves and that each `.wpfx` declares vertex and fragment stages. The script validates the source tree only; GLSL compilation happens in-engine (glslang) at load time, and shader behavior still needs a graphical run with validation enabled.
