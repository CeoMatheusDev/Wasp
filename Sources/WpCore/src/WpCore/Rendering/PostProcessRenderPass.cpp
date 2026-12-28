/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <tracy/Tracy.hpp>

#include <WpCore/ECS/Components/CPostProcessStack.h>
#include <WpCore/Rendering/PostProcessRenderPass.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Rendering/FramebufferUtil.h>
#include <WpCore/Rendering/SceneRenderer.h>
#include <WpCore/ResourceManagement/ShaderManager.h>

#include <WpRendering/Core/CompositeRenderer.h>
#include <WpRendering/Utils/Profiling.h>

WpCore::Rendering::PostProcessRenderPass::PostProcessRenderPass(WpRendering::Core::CompositeRenderer& p_renderer) :
	WpRendering::Core::ARenderPass(p_renderer),
	m_pingPongBuffers{ "PostProcessBlit" }
{
	for (auto& buffer : m_pingPongBuffers.GetFramebuffers())
	{
		WpCore::Rendering::FramebufferUtil::SetupFramebuffer(
			buffer, 1, 1, false, false, false
		);
	}

	m_blitMaterial.SetShader(WPSERVICE(WpCore::ResourceManagement::ShaderManager)[":Shaders\\PostProcess\\Blit.wpfx"]);
	m_gammaMaterial.SetShader(WPSERVICE(WpCore::ResourceManagement::ShaderManager)[":Shaders\\PostProcess\\GammaEncode.wpfx"]);

	// Instantiate available effects
	m_effects.reserve(4);
	m_effects.push_back(std::make_unique<WpCore::Rendering::PostProcess::AutoExposureEffect>(p_renderer));
	m_effects.push_back(std::make_unique<WpCore::Rendering::PostProcess::BloomEffect>(p_renderer));
	m_effects.push_back(std::make_unique<WpCore::Rendering::PostProcess::TonemappingEffect>(p_renderer));
	m_effects.push_back(std::make_unique<WpCore::Rendering::PostProcess::FXAAEffect>(p_renderer));
}

WpTools::Utils::OptRef<const WpCore::Rendering::PostProcess::PostProcessStack> FindPostProcessStack(WpCore::SceneSystem::Scene& p_scene)
{
	auto& postProcessStacks = p_scene.GetFastAccessComponents().postProcessStacks;

	for (auto postProcessStack : postProcessStacks)
	{
		if (postProcessStack && postProcessStack->owner.IsActive())
		{
			return postProcessStack->GetStack();
		}
	}

	return std::nullopt;
}

void WpCore::Rendering::PostProcessRenderPass::Draw(WpRendering::Data::PipelineState p_pso)
{
	ZoneScoped;
	TracyGpuZone("PostProcessRenderPass");

	auto& sceneDescriptor = m_renderer.GetDescriptor<WpCore::Rendering::SceneRenderer::SceneDescriptor>();
	auto& scene = sceneDescriptor.scene;

	if (auto stack = FindPostProcessStack(scene))
	{
		auto& framebuffer = m_renderer.GetFrameDescriptor().outputBuffer.value();

		m_renderer.Blit(p_pso, framebuffer, m_pingPongBuffers[0], m_blitMaterial);

		for (auto& effect : m_effects)
		{
			if (effect)
			{
				auto& effectRef = *effect;
				const auto& effectType = typeid(effectRef);
				const auto& settings = stack->Get(effectType);

				if (effect->IsApplicable(settings))
				{
					effect->Draw(
						p_pso,
						m_pingPongBuffers[0],
						m_pingPongBuffers[1],
						settings
					);

					++m_pingPongBuffers;
				}
			}
		}

		m_renderer.Blit(p_pso, m_pingPongBuffers[0], framebuffer, m_blitMaterial);
	}
	else
	{
		/* No stack: the scene target is linear, so nothing applied the display
		 * curve yet. Encode it through the ping-pong buffer (a framebuffer
		 * cannot sample itself), which keeps the output buffer display-referred
		 * for every scene - the present blit only copies values. */
		auto& framebuffer = m_renderer.GetFrameDescriptor().outputBuffer.value();

		m_renderer.Blit(p_pso, framebuffer, m_pingPongBuffers[0], m_blitMaterial);
		m_renderer.Blit(p_pso, m_pingPongBuffers[0], framebuffer, m_gammaMaterial);
	}
}
