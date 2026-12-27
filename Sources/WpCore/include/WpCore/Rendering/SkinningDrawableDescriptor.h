/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

#include <WpMaths/FMatrix4.h>

namespace WpCore::Rendering
{
	/**
	* Descriptor attached to drawables that require skinning.
	*/
	struct SkinningDrawableDescriptor
	{
		const WpMaths::FMatrix4* matrices = nullptr;
		uint32_t count = 0;
		uint64_t poseVersion = 0;
		float boundsScale = 1.0f;
	};
}
