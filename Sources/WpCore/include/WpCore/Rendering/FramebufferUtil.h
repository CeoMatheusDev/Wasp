/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

#include <WpRendering/Graphics/Framebuffer.h>

namespace WpCore::Rendering::FramebufferUtil
{
	/**
	* Prepare the given framebuffer for rendering by attaching
	* the necessary textures and renderbuffers.
	* @note This overload gives more control over the texture desc.
	* @param p_framebuffer
	* @param p_textureDesc
	* @param p_useDepth
	* @param p_useStencil
	*/
	void SetupFramebuffer(
		WpRendering::Graphics::Framebuffer& p_framebuffer,
		const WpRendering::Data::TextureDesc& p_textureDesc,
		bool p_useDepth = true,
		bool p_useStencil = false
	);

	/**
	* Prepare the given framebuffer for rendering by attaching
	* the necessary textures and renderbuffers
	* @param p_framebuffer
	* @param p_width
	* @param p_height
	* @param p_useDepth
	* @param p_useStencil
	* @param p_useMipMaps
	*/
	void SetupFramebuffer(
		WpRendering::Graphics::Framebuffer& p_framebuffer,
		uint32_t p_width = 0,
		uint32_t p_height = 0,
		bool p_useDepth = true,
		bool p_useStencil = false,
		bool p_useMipMaps = false,
		bool p_srgbColor = false
	);
}
