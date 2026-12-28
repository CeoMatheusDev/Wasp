/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include<format>

#include <WpCore/Rendering/FramebufferUtil.h>
#include <WpRendering/Graphics/Framebuffer.h>
#include <WpRendering/Graphics/Renderbuffer.h>
#include <WpRendering/Graphics/Texture.h>

namespace WpCore::Rendering::FramebufferUtil
{
	void SetupFramebuffer(
		WpRendering::Graphics::Framebuffer& p_framebuffer,
		const WpRendering::Data::TextureDesc& p_textureDesc,
		bool p_useDepth,
		bool p_useStencil
	)
	{
		using namespace WpRendering::Types;

		const auto renderTexture = std::make_shared<WpRendering::Graphics::Texture>(
			ETextureType::TEXTURE_2D,
			std::format(
				"{}/Color",
				p_framebuffer.GetName()
			)
		);

		renderTexture->Allocate(p_textureDesc);
		p_framebuffer.Attach(renderTexture, EFramebufferAttachment::COLOR);

		if (p_useDepth || p_useStencil)
		{
			const auto renderbuffer = std::make_shared<WpRendering::Graphics::Renderbuffer>();
			const auto internalFormat = p_useStencil ? EInternalFormat::DEPTH_STENCIL : EInternalFormat::DEPTH_COMPONENT;
			renderbuffer->Allocate(p_textureDesc.width, p_textureDesc.height, internalFormat);
			if (p_useStencil)
			{
				p_framebuffer.Attach(renderbuffer, EFramebufferAttachment::STENCIL);
			}
			if (p_useDepth)
			{
				p_framebuffer.Attach(renderbuffer, EFramebufferAttachment::DEPTH);
			}
		}

		p_framebuffer.Validate();
	}

	void SetupFramebuffer(
		WpRendering::Graphics::Framebuffer& p_framebuffer,
		uint32_t p_width,
		uint32_t p_height,
		bool p_useDepth,
		bool p_useStencil,
		bool p_useMipMaps,
		bool p_srgbColor
	)
	{
		using namespace WpRendering::Types;
		using namespace WpRendering::Data;

		p_width = static_cast<uint16_t>(std::max(1u, p_width));
		p_height = static_cast<uint16_t>(std::max(1u, p_height));

		TextureDesc renderTextureDesc{
			.width = p_width,
			.height = p_height,
			.minFilter = p_useMipMaps ? ETextureFilteringMode::LINEAR_MIPMAP_LINEAR : ETextureFilteringMode::LINEAR,
			.magFilter = ETextureFilteringMode::LINEAR,
			/* Edge clamp, not border: the post-process effects (FXAA, bloom) read
			 * slightly outside the [0,1] range at the screen border, and a black
			 * border makes those pixels darker than the rest of the image */
			.horizontalWrap = ETextureWrapMode::CLAMP_TO_EDGE,
			.verticalWrap = ETextureWrapMode::CLAMP_TO_EDGE,
			/* false (default) is what the render chain uses: RGBA32F, linear and
			 * HDR-capable, so lighting/bloom/tone mapping work on unbounded
			 * values. true is an 8-bit SRGB8_ALPHA8 attachment, where the
			 * hardware converts linear shader output to sRGB on write: it can
			 * neither hold HDR nor be sampled as linear by another pass, so it
			 * is only for final LDR targets whose shader outputs linear. */
			.internalFormat = p_srgbColor ? EInternalFormat::SRGB8_ALPHA8 : EInternalFormat::RGBA32F,
			.useMipMaps = p_useMipMaps,
			.mutableDesc = MutableTextureDesc{
				.format = EFormat::RGBA,
				.type = EPixelDataType::FLOAT
			}
		};

		SetupFramebuffer(
			p_framebuffer,
			renderTextureDesc,
			p_useDepth,
			p_useStencil
		);
	}
}
