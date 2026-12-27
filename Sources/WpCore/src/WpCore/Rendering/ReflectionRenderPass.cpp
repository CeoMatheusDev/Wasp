/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <ranges>

#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Rendering/EngineBufferRenderFeature.h>
#include <WpCore/Rendering/EngineDrawableDescriptor.h>
#include <WpCore/Rendering/ReflectionRenderFeature.h>
#include <WpCore/Rendering/ReflectionRenderPass.h>
#include <WpCore/Rendering/SceneRenderer.h>
#include <WpCore/ResourceManagement/ShaderManager.h>

#include <WpRendering/Utils/Profiling.h>

namespace
{
	constexpr uint32_t kProbeFaceCount = 6;
	const WpMaths::FVector3 kCubeFaceRotations[kProbeFaceCount] = {
		{ 0.0f, -90.0f, 180.0f },	// (Right)
		{ 0.0f, 90.0f, 180.0f },	// (Left)
		{ 90.0f, 0.0f, 180.0f },	// (Top)
		{ -90.0f, 0.0f, 180.0f },	// (Bottom)
		{ 0.0f, 0.0f, 180.0f },		// (Front)
		{ 0.0f, -180.0f, 180.0f }	// (Back)
	};
}

WpCore::Rendering::ReflectionRenderPass::ReflectionRenderPass(WpRendering::Core::CompositeRenderer& p_renderer) :
	WpRendering::Core::ARenderPass(p_renderer)
{
}

void WpCore::Rendering::ReflectionRenderPass::Draw(WpRendering::Data::PipelineState p_pso)
{
	ZoneScoped;
	TracyGpuZone("ReflectionRenderPass");

	using namespace WpCore::Rendering;

	auto& sceneDescriptor = m_renderer.GetDescriptor<SceneRenderer::SceneDescriptor>();
	auto& engineBufferRenderFeature = m_renderer.GetFeature<WpCore::Rendering::EngineBufferRenderFeature>();
	auto& reflectionDescriptor = m_renderer.GetDescriptor<WpCore::Rendering::ReflectionRenderFeature::ReflectionDescriptor>();
	auto& frameDescriptor = m_renderer.GetFrameDescriptor();

	for (auto reflectionProbeReference : reflectionDescriptor.reflectionProbes)
	{
		auto& reflectionProbe = reflectionProbeReference.get();

		const auto faceIndices = reflectionProbe._GetCaptureFaceIndices();

		// No faces to render, skip this probe.
		if (faceIndices.empty())
		{
			continue;
		}

		WpRendering::Entities::Camera reflectionCamera;

		reflectionCamera.SetPosition(
			reflectionProbe.owner.transform.GetWorldPosition() +
			reflectionProbe.GetCapturePosition()
		);

		auto& targetFramebuffer = reflectionProbe._GetTargetFramebuffer();

		reflectionCamera.SetFov(90.0f);
		const auto [width, height] = targetFramebuffer.GetSize();
		targetFramebuffer.Bind();
		m_renderer.SetViewport(0, 0, width, height);

		// Iterating over the given face indices, which determine if we
		// are rendering progressively (less than 6 faces per frame) or immediately (6 faces at once).
		for (auto faceIndex : faceIndices)
		{
			reflectionCamera.SetRotation(WpMaths::FQuaternion{ kCubeFaceRotations[faceIndex] });
			reflectionCamera.CacheMatrices(width, height);
			engineBufferRenderFeature.SetCamera(reflectionCamera);
			targetFramebuffer.SetLayer(faceIndex);
			m_renderer.Clear(true, true, true);
			_DrawReflections(p_pso, reflectionCamera);

			// If we just drew the last face, we notify the reflection probe that the cubemap is complete.
			if (faceIndex == 5)
			{
				reflectionProbe._NotifyCubemapComplete();
			}
		}

		targetFramebuffer.Unbind();
	}

	// Once we are done rendering all reflection probes,
	// we can restore the initial camera, unbind the framebuffer,
	// and reset the viewport.
	engineBufferRenderFeature.SetCamera(frameDescriptor.camera.value());

	if (auto output = frameDescriptor.outputBuffer)
	{
		output.value().Bind();
	}

	m_renderer.SetViewport(0, 0, frameDescriptor.renderWidth, frameDescriptor.renderHeight);
}

void WpCore::Rendering::ReflectionRenderPass::_DrawReflections(
	WpRendering::Data::PipelineState p_pso,
	const WpRendering::Entities::Camera& p_camera
)
{
	auto& drawables = m_renderer.GetDescriptor<SceneRenderer::SceneDrawablesDescriptor>();

	const auto filteredDrawables = static_cast<SceneRenderer&>(m_renderer).FilterDrawables(
		drawables,
		SceneRenderer::SceneDrawablesFilteringInput{
			.camera = p_camera,
			.frustumOverride = std::nullopt, // No frustum override for reflections
			.overrideMaterial = std::nullopt, // No override material for reflections
			.fallbackMaterial = std::nullopt, // No fallback material for reflections
			.requiredVisibilityFlags = EVisibilityFlags::REFLECTION,
			.includeUI = false, // Exclude UI elements from contribution
		}
	);

	auto captureDrawable = [&](const WpRendering::Entities::Drawable& drawable) {
		if (drawable.material && drawable.material->IsCapturedByReflectionProbes())
		{
			auto drawableCopy = drawable;
			drawableCopy.pass = "REFLECTION_PASS";
			m_renderer.DrawEntity(p_pso, drawableCopy);
		}
	};

	for (const auto& drawable : filteredDrawables.opaques | std::views::values)
	{
		captureDrawable(drawable);
	}

	for (const auto& drawable : filteredDrawables.transparents | std::views::values)
	{
		captureDrawable(drawable);
	}
}
