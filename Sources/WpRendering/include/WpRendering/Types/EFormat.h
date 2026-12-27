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
	* Base texture formats (channel layouts)
	*/
	enum class EFormat : uint8_t
	{
		RED,
		RG,
		RGB,
		BGR,
		RGBA,
		BGRA,
		DEPTH_COMPONENT,
		DEPTH_STENCIL
	};
}
