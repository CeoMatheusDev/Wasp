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

	/* The same light the shadow pass rendered and the one flagged as a shadow caster
	 * in the light SSBO. Picking it here with a rule of its own is exactly how the
	 * material ended up sampling a map that belonged to another light. */
	const auto shadowMapOwner = WpRendering::Features::FindShadowMapOwner(lightDescriptor.lights);

	if (!shadowMapOwner)
	{
		return;
	}

	auto& light = shadowMapOwner.value();

	WPASSERT(light.IsSetupForShadowRendering(), "This light isn't setup for shadow rendering");

	const auto shadowTex = light.shadowBuffer->GetAttachment<WpRendering::Graphics::Texture>(
		WpRendering::Types::EFramebufferAttachment::DEPTH
	);

	material.SetProperty("_ShadowMap", shadowTex, true);
	material.SetProperty("_LightSpaceMatrix", light.lightSpaceMatrix.value(), true);
}

