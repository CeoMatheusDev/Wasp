/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cmath>

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Rendering/FramebufferUtil.h>
#include <WpCore/Rendering/PostProcess/BloomEffect.h>
#include <WpCore/ResourceManagement/ShaderManager.h>
#include <WpRendering/Utils/Profiling.h>

#include <WpRendering/Data/TextureDesc.h>

// Implementation reference: https://learnopengl.com/Guest-Articles/2022/Phys.-Based-Bloom

// Additional private constants for the bloom effect
namespace WpCore::Rendering::PostProcess::BloomConstants
{
	constexpr float kFilterRadius = 0.005f;
}

namespace
{
	const auto kBloomTextureDesc = WpRendering::Data::TextureDesc{
		.width = 1, // Unknown size at this point
		.height = 1,
		.minFilter = WpRendering::Types::ETextureFilteringMode::LINEAR,
		.magFilter = WpRendering::Types::ETextureFilteringMode::LINEAR,
		.horizontalWrap = WpRendering::Types::ETextureWrapMode::CLAMP_TO_EDGE,
		.verticalWrap = WpRendering::Types::ETextureWrapMode::CLAMP_TO_EDGE,
		.internalFormat = WpRendering::Types::EInternalFormat::RGBA32F,
		.useMipMaps = false,
		.mutableDesc = WpRendering::Data::MutableTextureDesc{
			.format = WpRendering::Types::EFormat::RGBA,
			.type = WpRendering::Types::EPixelDataType::FLOAT
		}
	};

	struct BloomPass
	{
		uint16_t width;
		uint16_t height;
		WpRendering::Graphics::Framebuffer& target;
	};
}

WpCore::Rendering::PostProcess::BloomEffect::BloomEffect(WpRendering::Core::CompositeRenderer& p_renderer) :
	AEffect(p_renderer),
	m_bloomSamplingBuffers{
		WpRendering::Graphics::Framebuffer{"BloomSamplingBuffer0"},
		WpRendering::Graphics::Framebuffer{"BloomSamplingBuffer1"},
		WpRendering::Graphics::Framebuffer{"BloomSamplingBuffer2"},
		WpRendering::Graphics::Framebuffer{"BloomSamplingBuffer3"},
		WpRendering::Graphics::Framebuffer{"BloomSamplingBuffer4"},
		WpRendering::Graphics::Framebuffer{"BloomSamplingBuffer5"},
		WpRendering::Graphics::Framebuffer{"BloomSamplingBuffer6"},
		WpRendering::Graphics::Framebuffer{"BloomSamplingBuffer7"},
		WpRendering::Graphics::Framebuffer{"BloomSamplingBuffer8"},
		WpRendering::Graphics::Framebuffer{"BloomSamplingBuffer9"}
	},
	m_bloomOutputBuffer{ "BloomOutputBuffer" }
{
	// Prepare sampling buffers (for downsampling and upsampling).
	// We don't use a ping-pong buffer here, since we need to keep all the intermediate results.
	for (auto& buffer : m_bloomSamplingBuffers)
	{
		FramebufferUtil::SetupFramebuffer(buffer, kBloomTextureDesc, false, false);
	}

	// Prepare bloom output buffer.
	FramebufferUtil::SetupFramebuffer(m_bloomOutputBuffer, kBloomTextureDesc, false, false);

	auto& shaderManager = WPSERVICE(WpCore::ResourceManagement::ShaderManager);

	m_downsamplingMaterial.SetShader(shaderManager[":Shaders\\PostProcess\\BloomDownsampling.wpfx"]);
	m_upsamplingMaterial.SetShader(shaderManager[":Shaders\\PostProcess\\BloomUpsampling.wpfx"]);
	m_bloomMaterial.SetShader(shaderManager[":Shaders\\PostProcess\\Bloom.wpfx"]);

	// Since we want to use blending during the upsampling pass, we need to set up the material
	// manually. The EBlitFlag::USE_MATERIAL_STATE_MASK will be used to enforce these settings.
	m_upsamplingMaterial.SetDepthWriting(false);
	m_upsamplingMaterial.SetColorWriting(true);
	m_upsamplingMaterial.SetBlendable(true);
	m_upsamplingMaterial.SetFrontfaceCulling(false);
	m_upsamplingMaterial.SetBackfaceCulling(false);
	m_upsamplingMaterial.SetDepthTest(false);
}

bool WpCore::Rendering::PostProcess::BloomEffect::IsApplicable(const EffectSettings& p_settings) const
{
	auto& bloomSettings = static_cast<const BloomSettings&>(p_settings);

	return
		AEffect::IsApplicable(p_settings) &&
		bloomSettings.intensity > 0.0f;
}

void WpCore::Rendering::PostProcess::BloomEffect::Draw(
	WpRendering::Data::PipelineState p_pso,
	WpRendering::Graphics::Framebuffer& p_src,
	WpRendering::Graphics::Framebuffer& p_dst,
	const EffectSettings& p_settings
)
{
	ZoneScoped;
	TracyGpuZone("BloomEffect");

	using enum WpRendering::Settings::EBlitFlags;

	const auto [refX, refY] = p_src.GetSize();

	WPASSERT(refX > 0 && refY > 0, "Invalid source framebuffer size");

	const auto& bloomSettings = static_cast<const BloomSettings&>(p_settings);
	const auto preferredPassCount = static_cast<uint32_t>(bloomSettings.passes);

	// We want to make sure we don't downsample too much (shouldn't go past 1x1).
	const auto maxPassCountForCurrentResolution = std::max(
		static_cast<uint32_t>(std::log2(refX)),
		static_cast<uint32_t>(std::log2(refY))
	);

	const auto maxPassCount = std::clamp(
		preferredPassCount,
		BloomConstants::kMinPassCount,
		std::min(maxPassCountForCurrentResolution, BloomConstants::kMaxPassCount)
	);

	const auto passCount = std::min(preferredPassCount, maxPassCount);

	/* The output buffer is the target of the last upsampling pass, and that pass
	 * does not resize its destination (the mip sizes are explicit), so it has to
	 * be sized here - it used to be resized by the full-resolution copy that the
	 * effect no longer does. */
	m_bloomOutputBuffer.Resize(refX, refY);

	std::vector<BloomPass> bloomMips;
	bloomMips.reserve(passCount);

	for (uint32_t i = 0; i < passCount; ++i)
	{
		// (value >> i) is equivalent to (value / 2^i),
		// so we essentially get half the resolution each time.
		const uint16_t width = refX >> (i + 1);
		const uint16_t height = refY >> (i + 1);
		auto& target = m_bloomSamplingBuffers[i];
		target.Resize(width, height);
		bloomMips.emplace_back(width, height, target);
	}

	/* The downsampling reads the source directly: the effect never writes to it,
	 * and skipping the full-resolution copy saves one blit per frame. The
	 * bright-pass threshold is applied by the first downsample (BRIGHT_PASS),
	 * so the blur only ever carries the bright pixels. */
	m_downsamplingMaterial.SetProperty("_Threshold", bloomSettings.threshold, true);
	m_downsamplingMaterial.SetProperty("_SoftKnee", bloomSettings.softKnee, true);

	auto downsamplingPass = [&](
		WpRendering::Graphics::Framebuffer& p_src,
		WpRendering::Graphics::Framebuffer& p_dst,
		const WpMaths::FVector2& p_srcRes 
	) {
		m_downsamplingMaterial.SetProperty("_InputResolution", p_srcRes, true);
		m_renderer.Blit(p_pso, p_src, p_dst, m_downsamplingMaterial, DEFAULT & ~RESIZE_DST_TO_MATCH_SRC);
	};

	// First downsample pass: bright-pass + karis average (the karis average
	// weights each 2x2 block by luminance, which is what kills the fireflies the
	// bright-pass would otherwise amplify)
	m_downsamplingMaterial.SetFeatures({ "KARIS_AVERAGE", "BRIGHT_PASS" });
	downsamplingPass(p_src, bloomMips[0].target, {
		static_cast<float>(refX),
		static_cast<float>(refY)
	});

	// Subsequent downsample passes don't need the karis average filter
	m_downsamplingMaterial.SetFeatures({});

	// Downsample the remaining passes (passCount - 1)
	for (uint32_t i = 1; i < passCount; ++i)
	{
		auto& src = bloomMips[i - 1];
		auto& dst = bloomMips[i];

		downsamplingPass(src.target, dst.target, {
			static_cast<float>(src.width),
			static_cast<float>(src.height)
		});
	}

	// Custom PSO for the upsampling pass, allowing us to use additive blending (accumulation)
	auto upsamplingPSO = p_pso;
	upsamplingPSO.blendingSrcFactor = WpRendering::Types::EBlendingFactor::ONE;
	upsamplingPSO.blendingDestFactor = WpRendering::Types::EBlendingFactor::ONE;
	upsamplingPSO.blendingEquation = WpRendering::Types::EBlendingEquation::FUNC_ADD;

	m_upsamplingMaterial.SetProperty("_FilterRadius", BloomConstants::kFilterRadius, true);

	auto upsamplingPass = [&](
		WpRendering::Graphics::Framebuffer& p_src,
		WpRendering::Graphics::Framebuffer& p_dst
	) {
		m_renderer.Blit(upsamplingPSO, p_src, p_dst, m_upsamplingMaterial, (DEFAULT & ~RESIZE_DST_TO_MATCH_SRC) | USE_MATERIAL_STATE_MASK);
	};

	// Blur and upsample back to the original resolution
	for (int32_t i = passCount - 1; i > 0; --i)
	{
		upsamplingPass(bloomMips[i].target, bloomMips[i - 1].target);
	}

	/* The last upsample produces the glow itself, so it must replace the
	 * content of the output buffer instead of accumulating on it: there is no
	 * full-resolution copy filling it anymore, and blending would add the
	 * leftover of the previous frame (a feedback loop). */
	m_upsamplingMaterial.SetBlendable(false);
	upsamplingPass(bloomMips[0].target, m_bloomOutputBuffer);
	m_upsamplingMaterial.SetBlendable(true);

	// Final pass, add the blurred bright pixels on top of the input image
	// (see Bloom.wpfx: the strength is an additive factor, not a mix factor)
	const auto bloomTex = m_bloomOutputBuffer.GetAttachment<WpRendering::Graphics::Texture>(WpRendering::Types::EFramebufferAttachment::COLOR);
	m_bloomMaterial.SetProperty("_BloomTexture", bloomTex);
	m_bloomMaterial.SetProperty("_BloomStrength", std::min(bloomSettings.intensity * 0.04f, 1.0f));
	m_renderer.Blit(p_pso, p_src, p_dst, m_bloomMaterial);
}
