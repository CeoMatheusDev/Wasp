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
	* Rasterization (polygon) modes
	*/
	enum class ERasterizationMode : uint8_t
	{
		POINT,
		LINE,
		FILL
	};
}
