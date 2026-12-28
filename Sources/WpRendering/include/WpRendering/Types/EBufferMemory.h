/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

namespace WpRendering::Types
{
	/**
	* Where a buffer lives in memory.
	* @note Vulkan exposes both kinds through the same handle, but the choice
	* changes how the buffer can be written:
	* - HOST_VISIBLE buffers are mapped for their whole lifetime, so Upload() is
	*   a memcpy. Right for data rewritten often (per-frame uniforms).
	* - DEVICE_LOCAL buffers live in VRAM, which is what the GPU wants to read
	*   vertex/index data from. Upload() then goes through a staging buffer,
	*   which is a copy instead of a pointer write, so only right for data
	*   written rarely (mesh upload).
	*/
	enum class EBufferMemory : uint8_t
	{
		HOST_VISIBLE	= 0,
		DEVICE_LOCAL	= 1
	};
}
