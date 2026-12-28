/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Types/EFormat.h>
#include <WpRendering/Types/EInternalFormat.h>
#include <WpRendering/Types/EPixelDataType.h>
#include <WpRendering/Types/ETextureFilteringMode.h>
#include <WpRendering/Types/ETextureWrapMode.h>

#include <optional>

namespace WpRendering::Data
{
	/**
	* Structure that holds additional data for mutable (renderable) textures
	*/
	struct MutableTextureDesc
	{
		Types::EFormat format = Types::EFormat::RGBA;
		Types::EPixelDataType type = Types::EPixelDataType::UNSIGNED_BYTE;
		const void* data = nullptr;
	};

	/**
	* Structure that holds the description of a texture
	*/
	struct TextureDesc
	{
		uint32_t width = 0;
		uint32_t height = 0;
		Types::ETextureFilteringMode minFilter = Types::ETextureFilteringMode::LINEAR_MIPMAP_LINEAR;
		Types::ETextureFilteringMode magFilter = Types::ETextureFilteringMode::LINEAR;
		Types::ETextureWrapMode horizontalWrap = Types::ETextureWrapMode::REPEAT;
		Types::ETextureWrapMode verticalWrap = Types::ETextureWrapMode::REPEAT;
		Types::EInternalFormat internalFormat = Types::EInternalFormat::RGBA;
		bool useMipMaps = true;
		/**
		* Anisotropic filtering level of the sampler.
		* @note 0 means "automatic": 8x for mipmapped textures (where the
		* anisotropic footprint is what makes a floor blurry towards the
		* horizon) and 1x (off) for the rest. The value is clamped to the
		* device limit and ignored when the device does not support
		* samplerAnisotropy. Use 1 to force it off (pixel art, UI, picking).
		*/
		uint32_t anisotropyLevel = 0;
		std::optional<MutableTextureDesc> mutableDesc = std::nullopt;
	};
}
