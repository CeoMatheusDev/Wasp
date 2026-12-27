/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Core/ARenderPass.h>
#include <WpRendering/Graphics/Framebuffer.h>
#include <WpCore/Rendering/PostProcess/AEffect.h>
#include <WpCore/SceneSystem/Scene.h>

namespace WpCore::Rendering
{
	/**
	* Draw reflections
	*/
	class ReflectionRenderPass : public WpRendering::Core::ARenderPass
	{
	public:
		/**
		* Constructor of the post-process render pass
		* @param p_renderer
		*/
		ReflectionRenderPass(WpRendering::Core::CompositeRenderer& p_renderer);

	protected:
		virtual void Draw(WpRendering::Data::PipelineState p_pso) override;

		void _DrawReflections(
			WpRendering::Data::PipelineState p_pso,
			const WpRendering::Entities::Camera& p_camera
		);
	};
}
