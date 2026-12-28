/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Rendering/PostProcess/TonemappingEffect.h>
#include <WpCore/ResourceManagement/ShaderManager.h>
#include <WpRendering/Utils/Profiling.h>

WpCore::Rendering::PostProcess::TonemappingEffect::TonemappingEffect(WpRendering::Core::CompositeRenderer& p_renderer) : AEffect(p_renderer)
{
	m_tonemappingMaterial.SetShader(WPSERVICE(WpCore::ResourceManagement::ShaderManager)[":Shaders\\PostProcess\\Tonemapping.wpfx"]);
}

void WpCore::Rendering::PostProcess::TonemappingEffect::Draw(
	WpRendering::Data::PipelineState p_pso,
	WpRendering::Graphics::Framebuffer& p_src,
	WpRendering::Graphics::Framebuffer& p_dst,
	const EffectSettings& p_settings
)
{
	ZoneScoped;
	TracyGpuZone("TonemappingEffect");

	const auto& tonemappingSettings = static_cast<const TonemappingSettings&>(p_settings);

	// Tonemapping
	m_tonemappingMaterial.SetProperty("_Exposure", tonemappingSettings.exposure, true);
	m_tonemappingMaterial.SetProperty("_Mode", static_cast<int>(tonemappingSettings.mode), true);
	/* Always encode here: the render targets are linear (the scene target is
	 * RGBA32F and the swapchain is UNORM), so this pass is the frame's single
	 * conversion to display values. The setting is kept in the file format
	 * only for compatibility - with a linear target, not encoding here means
	 * presenting a dark, unencoded image. */
	m_tonemappingMaterial.SetProperty("_GammaCorrection", 1, true);
	m_renderer.Blit(p_pso, p_src, p_dst, m_tonemappingMaterial);
}
