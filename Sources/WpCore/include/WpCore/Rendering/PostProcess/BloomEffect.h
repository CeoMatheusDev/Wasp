/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpCore/Rendering/PostProcess/AEffect.h>
#include <WpRendering/Data/Material.h>
#include <WpRendering/Graphics/Framebuffer.h>

namespace WpCore::Rendering::PostProcess
{
	namespace BloomConstants
	{
		constexpr uint32_t kMinPassCount = 1;
		constexpr uint32_t kMaxPassCount = 10;
		constexpr float kMaxBloomIntensity = 1.0f / 0.04f; // 0.04f being the default internal interpolation factor.
	}

	/**
	* Settings for the BloomEffect
	*/
	struct BloomSettings : public EffectSettings
	{
		float intensity = 1.0f;
		int passes = 6;
	};

	/**
	* Bloom post-processing effect:
	* This effect will make the bright parts of the image glow
	*/
	class BloomEffect : public AEffect
	{
	public:
		/**
		* Constructor of the BloomEffect class
		* @param p_renderer
		*/
		BloomEffect(WpRendering::Core::CompositeRenderer& p_renderer);

		/**
		* Returns true if the effect is applicable with the given settings.
		* If the effect is not applicable, it will be skipped by the post processing render pass
		* @param p_settings
		*/
		virtual bool IsApplicable(const EffectSettings& p_settings) const override;

		/**
		* Render the bloom effect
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
		std::array<WpRendering::Graphics::Framebuffer, BloomConstants::kMaxPassCount> m_bloomSamplingBuffers;
		WpRendering::Graphics::Framebuffer m_bloomOutputBuffer;
		WpRendering::Data::Material m_downsamplingMaterial;
		WpRendering::Data::Material m_upsamplingMaterial;
		WpRendering::Data::Material m_bloomMaterial;
		WpRendering::Data::Material m_blitMaterial;
	};
}
