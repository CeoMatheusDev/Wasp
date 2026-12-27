/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpTools/Utils/OptRef.h>

#include <WpRendering/Entities/Camera.h>

#include <WpRendering/Graphics/Framebuffer.h>

namespace WpRendering::Data
{
	/**
	* Describe how a given frame should be rendered
	*/
	struct FrameDescriptor
	{
		uint16_t renderWidth = 0;
		uint16_t renderHeight = 0;
		WpTools::Utils::OptRef<WpRendering::Entities::Camera> camera;
		WpTools::Utils::OptRef<Graphics::Framebuffer> outputBuffer;

		/**
		* Ensures that the data provided in the frame descriptor is valid
		*/
		bool IsValid() const
		{
			return camera.has_value();
		}
	};
}
