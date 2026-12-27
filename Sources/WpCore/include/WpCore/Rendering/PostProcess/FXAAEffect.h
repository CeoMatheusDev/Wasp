/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpCore/Rendering/PostProcess/AEffect.h>
#include <WpRendering/Data/Material.h>

namespace WpCore::Rendering::PostProcess
{
	/**
	* Settings for the FXAA effect
	*/
	struct FXAASettings : public EffectSettings {};

	/**
	* Post-processing effect that applies FXAA (Fast Approximate Anti-Aliasing).
	*/
	class FXAAEffect : public AEffect
	{
	public:
		/**
		* Constructor of the FXAAEffect class
		* @param p_renderer
		*/
		FXAAEffect(WpRendering::Core::CompositeRenderer& p_renderer);

		/**
		* Render the FXAA effect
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
		) override;

	private:
		WpRendering::Data::Material m_material;
	};
}
