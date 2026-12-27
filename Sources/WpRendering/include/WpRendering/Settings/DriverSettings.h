/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <optional>

#include <WpWindowing/Window.h>

#include "WpRendering/Data/PipelineState.h"

namespace WpRendering::Settings
{
	/**
	* Settings that are sent to the driver at construction
	*/
	struct DriverSettings
	{
		bool debugMode = false;
		std::optional<WpRendering::Data::PipelineState> defaultPipelineState = std::nullopt;

		/**
		* Window used to create the Vulkan surface and swapchain.
		* @note Must outlive the driver.
		*/
		WpWindowing::Window* window = nullptr;
	};
}
