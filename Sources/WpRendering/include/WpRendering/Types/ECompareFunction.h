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
	* Comparison functions used by depth/stencil tests
	*/
	enum class ECompareFunction : uint8_t
	{
		NEVER,
		LESS,
		EQUAL,
		LESS_EQUAL,
		GREATER,
		NOT_EQUAL,
		GREATER_EQUAL,
		ALWAYS
	};
}
