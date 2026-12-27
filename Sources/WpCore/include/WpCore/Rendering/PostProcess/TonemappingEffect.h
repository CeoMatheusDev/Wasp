/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <chrono>

#include <WpCore/Rendering/PostProcess/AEffect.h>
#include <WpRendering/Data/Material.h>

namespace WpCore::Rendering::PostProcess
{
	/**
	* Enum of available tonemapping modes
	*/
	enum class ETonemappingMode
	{
		NEUTRAL = 0,
		REINHARD = 1,
		REINHARD_JODIE = 2,
		UNCHARTED2 = 3,
		UNCHARTED2_FILMIC = 4,
		ACES = 5
	};

	/**
	* Tonemapping effect settings
	*/
	struct TonemappingSettings : public EffectSettings
	{
		float exposure = 1.0f;
		ETonemappingMode mode = ETonemappingMode::NEUTRAL;
		/* Off by default: display framebuffers are sRGB, so the hardware
		 * applies the gamma encode when the final image is stored */
		bool gammaCorrection = false;
	};

	/**
	* Post-processing effect that applies Tonemapping
	* Remap HDR values to the LDR range.
	*/
	class TonemappingEffect : public AEffect
	{
	public:
		/**
		* Constructor of the TonemappingEffect class
		* @param p_renderer
		*/
		TonemappingEffect(WpRendering::Core::CompositeRenderer& p_renderer);

		/**
		* Render the Tonemapping effect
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
		WpRendering::Data::Material m_tonemappingMaterial;
	};
}
