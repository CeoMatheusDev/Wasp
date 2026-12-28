/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Core/ARenderPass.h>
#include <WpRendering/Graphics/Framebuffer.h>
#include <WpCore/Rendering/PingPongFramebuffer.h>
#include <WpCore/Rendering/PostProcess/AEffect.h>

namespace WpCore::Rendering
{
	/**
	* Draw post-processing effects
	*/
	class PostProcessRenderPass : public WpRendering::Core::ARenderPass
	{
	public:
		/**
		* Constructor of the post-process render pass
		* @param p_renderer
		*/
		PostProcessRenderPass(WpRendering::Core::CompositeRenderer& p_renderer);

	protected:
		virtual void Draw(WpRendering::Data::PipelineState p_pso) override;

	private:
		WpRendering::Data::Material m_blitMaterial;
		/* Applies the display curve when no post-process stack is active (the
		 * scene target is linear, so something has to encode the frame) */
		WpRendering::Data::Material m_gammaMaterial;
		std::vector<std::unique_ptr<PostProcess::AEffect>> m_effects;
		PingPongFramebuffer m_pingPongBuffers;
	};
}
