/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <concepts>

namespace WpRendering::Core
{
	class ARenderPass;
}

namespace WpRendering::Types
{
	template<typename T>
	concept RenderPassType = std::derived_from<T, WpRendering::Core::ARenderPass>;
}
