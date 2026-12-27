/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

namespace WpRendering::Settings
{
	/**
	* Projection modes, mostly used for cameras
	*/
	enum class EProjectionMode : uint8_t
	{
		ORTHOGRAPHIC,
		PERSPECTIVE
	};
}