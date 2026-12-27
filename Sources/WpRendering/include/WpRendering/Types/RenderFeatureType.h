/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <concepts>

namespace WpRendering::Features
{
	class ARenderFeature;
}

namespace WpRendering::Types
{
	template<typename T>
	concept RenderFeatureType = std::derived_from<T, WpRendering::Features::ARenderFeature>;
}
