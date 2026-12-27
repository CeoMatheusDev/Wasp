/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Rendering/PostProcess/FXAAEffect.h>
#include <WpCore/ResourceManagement/ShaderManager.h>
#include <WpRendering/Utils/Profiling.h>

WpCore::Rendering::PostProcess::FXAAEffect::FXAAEffect(WpRendering::Core::CompositeRenderer& p_renderer) : AEffect(p_renderer)
{
	m_material.SetShader(WPSERVICE(WpCore::ResourceManagement::ShaderManager)[":Shaders\\PostProcess\\FXAA.wpfx"]);
}

void WpCore::Rendering::PostProcess::FXAAEffect::Draw(
	WpRendering::Data::PipelineState p_pso,
	WpRendering::Graphics::Framebuffer& p_src,
	WpRendering::Graphics::Framebuffer& p_dst,
	const EffectSettings& p_settings
)
{
	ZoneScoped;
	TracyGpuZone("FXAAEffect");

	m_renderer.Blit(p_pso, p_src, p_dst, m_material);
}
