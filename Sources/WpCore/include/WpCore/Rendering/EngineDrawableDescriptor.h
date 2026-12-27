/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpMaths/FMatrix4.h>

namespace WpCore::Rendering
{
	/**
	* Descriptor for drawable entities that adds a model and a user matrix.
	* This descriptor, when added on a drawable, is read by the EngineBufferRenderFeature
	* and its data is uploaded to the GPU before issuing a draw call.
	*/
	struct EngineDrawableDescriptor
	{
		WpMaths::FMatrix4 modelMatrix;
		WpMaths::FMatrix4 userMatrix;
	};
}
