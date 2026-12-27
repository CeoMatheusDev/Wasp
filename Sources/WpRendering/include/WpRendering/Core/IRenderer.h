/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include "WpRendering/Data/FrameDescriptor.h"

namespace WpRendering::Core
{
	class IRenderer
	{
	public:
		virtual void BeginFrame(const Data::FrameDescriptor& p_frameDescriptor) = 0;
		virtual void DrawFrame() = 0;
		virtual void EndFrame() = 0;
	};
}