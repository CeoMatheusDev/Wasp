/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Core/ARenderPass.h>
#include <WpRendering/Data/Material.h>
#include <WpRendering/Core/CompositeRenderer.h>

namespace WpCore::Rendering::PostProcess
{
	/**
	* Base effect settings structure
	*/
	struct EffectSettings
	{
		bool enabled = true;
	};

	/**
	* Base class for any post-processing effect
	*/
	class AEffect
	{
	public:
		/**
		* Constructor of the effect class
		* @param p_renderer
		*/
		AEffect(WpRendering::Core::CompositeRenderer& p_renderer);

		/**
		* Virtual destructor
		*/
		virtual ~AEffect() = default;

		/**
		* Returns true if the effect is applicable with the given settings.
		* If the effect is not applicable, it will be skipped by the post processing render pass
		* @param p_settings
		*/
		virtual bool IsApplicable(const EffectSettings& p_settings) const;
		
		/**
		* Draw the effect
		* @note: make sure the effect is applicable before calling this method
		* @param p_pso
		* @param p_src
		* @param p_dst
		* @param p_settings
		*/
		virtual void Draw(
			WpRendering::Data::PipelineState p_pso,
			WpRendering::Graphics::Framebuffer& p_src,
			WpRendering::Graphics::Framebuffer& p_dst,
			const EffectSettings& p_settings
		) = 0;

	protected:
		WpRendering::Core::CompositeRenderer& m_renderer;
	};
}
