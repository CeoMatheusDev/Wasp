/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <tracy/Tracy.hpp>

#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/Rendering/ShadowRenderFeature.h>
#include <WpDebug/Logger.h>
#include <WpRendering/Features/LightingRenderFeature.h>

constexpr uint8_t kMaxShadowMaps = 1;

WpCore::Rendering::ShadowRenderFeature::ShadowRenderFeature(
	WpRendering::Core::CompositeRenderer& p_renderer,
	WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
) :
	ARenderFeature(p_renderer, p_executionPolicy)
{
}

void WpCore::Rendering::ShadowRenderFeature::OnBeforeDraw(WpRendering::Data::PipelineState& p_pso, const WpRendering::Entities::Drawable& p_drawable)
{
	ZoneScoped;

	auto& material = p_drawable.material.value();

	// Skip materials that aren't properly set to receive shadows.
	if (!material.IsShadowReceiver() || !material.HasProperty("_ShadowMap") || !material.HasProperty("_LightSpaceMatrix"))
	{
		return;
	}

	WPASSERT(m_renderer.HasDescriptor<WpRendering::Features::LightingRenderFeature::LightingDescriptor>(), "Cannot find LightingDescriptor attached to this renderer");

	auto& lightDescriptor = m_renderer.GetDescriptor<WpRendering::Features::LightingRenderFeature::LightingDescriptor>();

	uint8_t lightIndex = 0;

	for (auto lightReference : lightDescriptor.lights)
	{
		const auto& light = lightReference.get();

		if (!light.castShadows) continue;

		if (lightIndex >= kMaxShadowMaps)
		{
			WPLOG_WARNING("ShadowRenderFeature does not support more than one shadow casting directional light at the moment");
			continue;
		}

		if (light.type == WpRendering::Settings::ELightType::DIRECTIONAL)
		{
			WPASSERT(light.IsSetupForShadowRendering(), "This light isn't setup for shadow rendering");

			const auto shadowTex = light.shadowBuffer->GetAttachment<WpRendering::Graphics::Texture>(
				WpRendering::Types::EFramebufferAttachment::DEPTH
			);

			material.SetProperty("_ShadowMap", shadowTex, true);
			material.SetProperty("_LightSpaceMatrix", light.lightSpaceMatrix.value(), true);

			++lightIndex;
		}
	}
}

