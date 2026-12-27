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
	* Access hints that buffers can use
	* @note Kept from the OpenGL era for API compatibility: Vulkan buffers are
	* host-visible in WaspEngine, so the hint only documents the intent.
	*/
	enum class EAccessSpecifier : uint8_t
	{
		STREAM_DRAW,
		STREAM_READ,
		STREAM_COPY,
		DYNAMIC_DRAW,
		DYNAMIC_READ,
		DYNAMIC_COPY,
		STATIC_DRAW,
		STATIC_READ,
		STATIC_COPY
	};
}
