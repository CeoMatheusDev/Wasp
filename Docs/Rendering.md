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

One shadow map per frame, and **one light owns it**. That invariant is enforced in one place, `WpRendering::Features::FindShadowMapOwner`, and every consumer asks it instead of deriving its own rule:

- `ShadowRenderPass` renders that light into the depth map (it used to loop over every casting light, each one overwriting the same depth buffer).
- `ShadowRenderFeature` hands that light's texture and light-space matrix to the receiving materials.
- `Light::GenerateMatrix(bool ownsShadowMap)` packs the per-light "has shadow" flag the shader reads, and it is only set for the owner: a second directional caster is lit *without* shadows instead of being shadowed by the first light's map. The parameter defaults to `true`, so callers that never share a map (the editor's preview lighting) keep the old behaviour.

The flag travels *with* the light inside the SSBO instead of naming an index, so the frustum culling of the light upload (`LightingRenderFeature::OnBeginFrame` skips lights outside the light frustum) cannot make it point at the wrong light.

**Spot lights cast shadows too.** A directional light is an area over the world, so its shadow camera is orthographic, sized by `shadowAreaSize`, and can follow the view camera (with texel snapping). A spot light is a cone with an apex, so `Light::PrepareForShadowRendering` builds a *perspective* camera at the light: the field of view is the outer cutoff (a half angle in degrees) doubled plus a 10° margin — without the margin the PCF taps along the cone edge read outside the map and the shadow ends in a hard line — the near plane is `0.1` and the far plane is the light's effect range. The shader reuses the exact same path: `CalculateSpotLightContribution` takes the normal, the shadow map and the light-space matrix, and multiplies the light coefficient by `1 - CalculateShadow(...)`, so both biases and all the fades apply unchanged.

Point lights still do not cast shadows: they would need a cube map (six projections) rather than one, which is a different resource shape. A scene with more than one casting light gets a single warning that names the situation, and only the owner is shadowed.

Supporting more than one caster needs a shadow atlas (several tiles in one texture, single sampler) or a sampler array, plus a per-light light-space matrix and tile rect in the light SSBO — that is the next structural step for this area.

The quality/performance trade-off depends on shadow-map resolution, tap count, filtering, and the number of shadow-casting lights. Profile representative scenes before changing these parameters.

## Reflections and transmission

The image-based lighting path includes specular occlusion based on ambient occlusion, validation of reflection/refraction directions, bounded environment BRDF approximation terms, and clamping of transmission values. Refracted environment samples are tinted by the material albedo to approximate absorption.

Reflection probes and environment sampling are separate from direct-light evaluation. When modifying this path, validate smooth and rough materials, grazing angles, total internal reflection, and overlapping probes.

## Colour pipeline

The frame is linear until the very end, and it is converted to display values exactly once. This is the invariant to check whenever a pass, a render target or a swapchain format is added.

1. **Input textures are sRGB-authored but stored as UNORM.** Albedo, emissive and the other colour maps are 8-bit `RGBA8` (no hardware decode), so `PBRLightingModel` decodes the albedo with `pow(albedo, vec3(2.2))`. If a texture is ever loaded with an `SRGB8_ALPHA8` format, that `pow` has to go, otherwise the albedo is decoded twice.
2. **Every render target is linear.** `FramebufferUtil::SetupFramebuffer(..., p_srgbColor = false)` - the default, and what the game framebuffer and the editor view use - creates an `RGBA32F` colour attachment. Lighting accumulates values above 1.0 (emissives, bright speculars, the sun) and bloom/auto exposure/tone mapping need those values; an 8-bit sRGB attachment here clamps the frame to [0,1] and quantizes the whole chain to 8 bits before the tone mapper ever sees it. The flag still exists (`SRGB8_ALPHA8`) for final LDR targets whose shader outputs linear, but no pass in the engine chain needs it.
3. **HDR to LDR happens in one shader.** `Tonemapping.wpfx` multiplies by the exposure, applies the operator and then the gamma curve; the `TonemappingEffect` always enables it (`_GammaCorrection = 1`). The setting in the component is serialized for compatibility but no longer decides anything: with a linear target, not encoding there means presenting an unencoded (dark) image. The output of the pass is display-referred, in float.
4. **The fallback path encodes too.** A scene without a post-process stack still ends in a linear buffer, so `PostProcessRenderPass` blits through the ping-pong buffer with `GammaEncode.wpfx` (a framebuffer cannot sample itself). Both paths therefore leave the output buffer display-referred.
5. **FXAA runs after the tone mapper**, on display-referred values, which is where its luma-based edge detection is defined.
6. **The swapchain is UNORM, not sRGB** (`DriverSettings::srgbSwapchain = false`). The backbuffer is the last step, so it must not apply a transfer function on write: the value the shader produces is already display-referred. This also keeps the editor UI correct - ImGui authors its colours in sRGB and renders straight into the backbuffer. Presenting is a `vkCmdBlitImage` of the output buffer into the backbuffer image; per the Vulkan specification a blit converts unorm/float formats by value and only applies a transfer function when the destination is an sRGB format, which is exactly why the destination is UNORM here.

To verify the result: a mid-grey (`0.5`) written by a shader must appear as mid-grey (not `0.73`), a 10.0 HDR highlight must survive into the bloom and be compressed by the tone mapper instead of being clipped at 1.0, and the editor panels must look the same in a build with and without the post-process stack.

## Tone mapping and post-processing

The built-in standard material path uses an ACES-fitted tone-mapping curve when the post-processing stack is not active (`u_BuiltInToneMapping`, optionally followed by `u_BuiltInGammaCorrection` for materials drawn outside the post-process stack, like the editor's debug passes). The post-processing tone-mapping effect exposes multiple operators, including Neutral, Reinhard, Reinhard-Jodie, Uncharted 2, and ACES.

The post-processing stack also contains effects such as auto exposure, bloom, and FXAA.

Bloom is a bright-pass plus a mip chain (`BloomEffect`): the first downsample applies the threshold with a soft knee and the Karis average, the following passes blur the result down and then accumulate it back up, and `Bloom.wpfx` **adds** the glow to the image (`hdr + bloom * strength`). Two details matter here. The threshold (`threshold`, default `1.0`) is expressed in the same linear HDR units as the scene, **before** the exposure of the tone mapping pass, so a scene that raises its exposure should raise the threshold with it. And the glow texture contains only the bright pixels - the effect no longer copies the source image into its output buffer, so nothing else is added on top and the final composite is what makes the highlight bleed into its surroundings.

`softKnee` (default `0.5`, fraction of the threshold) fades the pixels just below the threshold in, which hides the transition; `0` gives a hard cut and visible rings around the glow. Strength is `intensity * 0.04` (capped at 1), the classic factor for this chain - the slider goes up to 25 for a saturated strength.

## Texture sampling

The sampler of a texture is built from its `TextureDesc`, and anisotropic filtering follows the same rule for every texture: mipmapped textures are created with 8x anisotropy (that is where it matters - a tiled floor blurred a few meters ahead), everything else with 1x, and depth formats always with 1x, because shadow maps are read with plain taps and a filtered depth gradient is not what the PCF kernel expects. `TextureDesc::anisotropyLevel` overrides it: `1` forces it off (pixel art, UI, picking) and `2..16` asks for that level, clamped to `VkPhysicalDeviceLimits::maxSamplerAnisotropy`.

None of that is free of setup: `samplerAnisotropy` is a device feature, enabled in `Driver::CreateDevice` only when the physical device reports it (`Driver::IsAnisotropicFilteringAvailable`). Creating a sampler with `anisotropyEnable` without the feature is invalid (`VUID-VkSamplerCreateInfo-anisotropyEnable-01070`), so the flag is never set blindly.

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

## Buffer memory

`WpRendering::Graphics::Buffer` exposes the memory domain chosen at allocation time (`Types::EBufferMemory`):

- **`HOST_VISIBLE`** (default): the allocation is mapped for its whole lifetime, so `Upload()` is a `memcpy` into mapped memory. This is the right choice for data rewritten every frame or every draw — the per-frame material uniform buffers (`Data::Material`) and the dynamic ring buffers written by `Driver::UploadGlobalBuffer`.
- **`DEVICE_LOCAL`**: the allocation lives in VRAM, which is what the GPU wants to read geometry from. There is no CPU pointer, so `Upload()` copies through a staging buffer: `Driver::UploadToDeviceLocalBuffer` allocates a temporary host-visible buffer, records `vkCmdCopyBuffer` plus the buffer memory barrier that makes the transfer visible to the vertex-input and shader stages, and then frees the staging buffer once the submission that contains the copy is done (immediately when the copy runs in a one-time command buffer, or through `RetireResource` when it is recorded into a frame command buffer).

Mesh vertex and index buffers (`Resources::Mesh`) are device-local and declare only the usage flags they need (`VERTEX_BUFFER`/`INDEX_BUFFER` plus `TRANSFER_DST`); the per-frame uniform buffers stay host-visible with `UNIFORM_BUFFER | TRANSFER_DST`.

Choosing the domain is a per-resource decision, not a global switch. Buffers whose contents change per frame must stay host-visible: making one device-local turns every update into a GPU copy plus a barrier, which is slower than the `memcpy` it replaces.

## Device memory

`Context::DeviceMemoryPool` sub-allocates `VkDeviceMemory`: instead of one `vkAllocateMemory` per resource (which runs into `VkPhysicalDeviceLimits::maxMemoryAllocationCount`, 4096 on most drivers, and costs a driver call each), the pool reserves a few large blocks per memory type and hands out ranges inside them. `Types::MemoryAllocation` is that range — memory handle, offset, size, and (for host-visible blocks) a pointer to the range.

- `Driver::AllocateMemory(requirements, properties, kind, alignment)` returns the range, `Driver::FreeMemory(allocation)` gives it back. `vkBindBufferMemory`/`vkBindImageMemory` take `allocation.offset`; nothing outside the pool calls `vkAllocateMemory`/`vkFreeMemory` any more.
- Blocks are per memory type **and** per `Types::EMemoryKind` (`BUFFER` or `IMAGE`). Buffers and images may only be neighbours when separated by `bufferImageGranularity`, so keeping them in separate blocks removes that padding instead of paying it on every allocation.
- Alignment is `VkMemoryRequirements::alignment`, raised to `minUniformBufferOffsetAlignment` when the buffer is created with `UNIFORM_BUFFER`/`STORAGE_BUFFER` usage: those buffers are addressed through a descriptor, and hardware wants the binding address aligned more than the 4/16 bytes the driver reports.
- Requests above 2 MiB (buffers) or 8 MiB (images) get a block of their own, so one large mesh does not fragment the shared block. Everything else shares an 8 MiB (host-visible) or 32 MiB (device-local) block.
- Host-visible blocks are mapped once, when they are created, and stay mapped; the allocation's `mapped` pointer already includes its offset, so `Upload()` is still a `memcpy` and no `vkMapMemory`/`vkUnmapMemory` happens per buffer. This assumes `HOST_COHERENT` memory — what every host-visible request in the engine asks for — and a non-coherent type only produces a one-time warning.
- The memory types are queried once, at device creation, and cached in both the pool and the driver (`Driver::m_memoryProperties`): `vkGetPhysicalDeviceMemoryProperties` is not free, and it used to be called by `Driver::FindMemoryType` for every allocation.
- Freeing a range never frees the block (except for a dedicated block, which exists for exactly one resource), so a level that allocates and frees repeatedly keeps reusing the same blocks. `Driver::~Driver` logs the final stats (`blocks`, `allocations`, used vs. reserved) and releases every block before destroying the device.

Still open in this area:

- The pool does not shrink: blocks stay reserved until the driver dies, and it does not defragment (a request that fits no free range simply creates a new block).
- This is an engine-owned allocator, not VMA: it has no VRAM budget handling, no `VK_EXT_memory_budget` fallback, no dedicated-vs-mapped heuristics beyond the size thresholds above.

## Global buffers (set = 1)

The engine uniform buffer (`binding 0`), the reflection probe UBO (`binding 1`), the lights SSBO (`binding 8`) and the skinning palette SSBO (`binding 9`) are not bound with their own descriptor sets: they are `*_DYNAMIC` descriptors of one shared set, and every draw passes the offsets through `vkCmdBindDescriptorSets`.

Each of those bindings owns one host-visible ring buffer per frame slot, written by `Driver::UploadGlobalBuffer`:

- **Bump allocation, not fixed regions.** An upload lands at the current cursor, aligned to `minUniformBufferOffsetAlignment` (UBO) or `minStorageBufferOffsetAlignment` (SSBO), and the cursor advances by the payload size. A frame only pays for the bytes it writes; the previous implementation reserved a fixed 2048 (UBO) or 256 (SSBO) regions per slot, which wasted most of the ring when payloads were small and silently overflowed when a frame had more uploads than regions.
- **The descriptor range is the widest payload of the binding**, not the ring size, because that is the window a draw reads from its dynamic offset. `offset + range` is kept inside the buffer, which is a requirement of dynamic-offset descriptors.
- **The cursor resets when the frame starts**, so the ring is reused, and `BindDescriptorSets` passes the offset of the most recent upload of the binding (offset 0 for persistent buffers registered through `RegisterGlobalBuffer`).
- **Growth happens at frame start, never mid-frame.** The ring starts at 256 KiB per slot; when a frame runs out of room the driver doubles it (up to 64 MiB) and rebuilds the buffer at the beginning of the next frame, where the slot fence has just been waited on and no draw has been recorded yet. Rebuilding mid-frame would rewrite the descriptor set and change what draws already recorded read.
- **Overflow policy.** If a frame still runs out of room (or a payload wider than the current range arrives after the frame has started using the binding), the driver logs one warning per frame and the remaining uploads of that frame reuse the most recent data of that binding. The frame is visually stale for that binding, not corrupt, and the next frame has the bigger ring/range.

What this replaced: `slotRegionSizes`/`dynamicIndex` with a fixed region count per slot. What is still missing if a single frame needs thousands of large uploads: per-draw descriptor sets or push constants (a real redesign of the data model, not a ring parameter).

## Pipeline cache

Pipelines are created on demand (per program, render pass, pipeline state and vertex layout) and cached in memory by the driver. On top of that, the driver owns a `VkPipelineCache`:

- It is created right after the logical device, before the swapchain, and is passed to every `vkCreateGraphicsPipelines` call.
- `DriverSettings::pipelineCachePath` points to a file. When it is set and readable, its contents are handed to `vkCreatePipelineCache` as initial data; the driver validates the blob header and silently ignores data produced by another driver, GPU, or engine version, so a stale file is harmless. If the blob is rejected, the driver logs a warning and retries with an empty cache instead of failing (a corrupt cache must never stop pipelines from being created).
- The cache is written back when the `Driver` is destroyed (the destructor awaits the device, then serializes `vkGetPipelineCacheData`). `Driver::SavePipelineCache()` and `SavePipelineCache(path)` remain public for applications that want to persist it earlier, for example after a level load that compiled many pipelines.
- Without a path the cache still exists in memory, which already deduplicates pipelines and makes them survive a swapchain recreation: `Driver::DestroySwapchain()` calls `DestroyPipelines()` before destroying the render pass, so pipelines created for the old backbuffer render pass are never reused.

Paths used by the applications:

| Application | Cache file |
| --- | --- |
| Editor and Project Hub | `WaspEngine/Wasp/Cache/pipeline_cache.bin` inside the user appdata folder (`%APPDATA%` on Windows, `$XDG_CONFIG_HOME` or `~/.config` on Linux), i.e. `WpEditor::Utils::FileSystem::kPipelineCacheFilePath` |
| Standalone runtime | `WaspEngine/WaspGame/Cache/pipeline_cache.bin` inside the same appdata folder |

The cache is machine-local state (it depends on the driver and the GPU), which is why it lives in the appdata folder instead of the packaged game data, and why it is not part of the build pipeline output.

Known gap: the lookup key is still a `std::string` built per draw from the program handle, the render pass handle, the pipeline state bytes, the primitive mode and the vertex attributes. Hashing a fixed-size struct (or storing a per-`VertexArray` hash) would remove that allocation; the cache itself does not need to change for it.

## GPU profiling

`TracyGpuZone("...")` records a real GPU timestamp, not a CPU zone. The plumbing:

- `Context::Driver::CreateGpuProfiler()` runs after `CreateCommandRecorders()` and creates Tracy's Vulkan context (`TracyVkContext`) with a spare one-time command buffer, which Tracy uses to calibrate the GPU clock. It is skipped (with a log line) when `DriverSettings::gpuProfiling` is false, when the graphics queue reports `timestampValidBits == 0`, or in Publish builds, where the instrumentation compiles out.
- The macro expands to `TracyVkNamedZone(ctx, ..., cmd, name, active)`, where `ctx` and `cmd` come from `Utils::GetTracyVkContext()` and `Utils::GetGpuProfilingCommandBuffer()`. That keeps every call site unchanged (`TracyGpuZone("OpaqueRenderPass");`), and the buffer is the frame's command buffer, so the zone must live inside the frame recording (the render passes do).
- `active` is `Utils::IsGpuProfilingAvailable()`: null context or no recording buffer means the zone object does nothing, which is also what keeps a null context from ever being dereferenced.
- `Driver` calls `Utils::CollectGpuProfiling(cmd)` right before `vkEndCommandBuffer` (both in the frame submit path and in the mid-frame `SubmitAndWait`). That is where Tracy reads the results and records the reset of the query range for the next frames. Both call sites collect *after* `EndCurrentRenderPass()`, because `vkCmdResetQueryPool` is only valid outside a render pass instance, while `vkCmdWriteTimestamp` inside one is allowed.
- Results lag one frame: Tracy reads with the availability bit and retries the remaining range on the next `Collect`, so nothing blocks the CPU waiting for the GPU.

Reading it: connect with Tracy, and the zones appear as a GPU timeline next to the CPU zones (`TracyGpuZone` used to be a CPU zone, so old captures show them in the wrong place). Without a profiler connected (`TRACY_ON_DEMAND`) no timestamps are recorded and the cost per zone is a null check.

## Validation and profiling

A shader change should be checked at several levels:

1. Confirm all engine shader includes resolve.
2. Compile affected shader stages with the same compiler path used by the engine.
3. Run the editor or runtime with Vulkan validation enabled where available.
4. Inspect representative materials, lights, shadows, probes, and post-processing settings.
5. Capture a GPU frame and profile affected passes before claiming a performance improvement.

Run `python3 Tests/Shaders/check_shaders.py` to verify that every `#include` in the engine/editor shader sources resolves and that each `.wpfx` declares vertex and fragment stages. The script validates the source tree only; GLSL compilation happens in-engine (glslang) at load time, and shader behavior still needs a graphical run with validation enabled.
