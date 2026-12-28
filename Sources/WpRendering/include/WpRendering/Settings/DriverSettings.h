/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <optional>
#include <string>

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

		/**
		* Enables the GPU timestamps reported by Tracy (Debug/Release builds only;
		* Publish builds compile the instrumentation out).
		* @note The driver creates Tracy's Vulkan context after the logical
		* device, which costs a few submissions at startup (Tracy calibrates the
		* GPU clock that way). Zones are only recorded while a profiler is
		* connected (TRACY_ON_DEMAND), so the per-frame cost without one is a
		* null check. Ignored when the graphics queue does not report
		* timestampValidBits (the driver logs it and keeps going).
		*/
		bool gpuProfiling = true;

		/**
		* File used to persist the VkPipelineCache between runs.
		* @note Empty disables persistence (the driver still keeps the cache in
		* memory for its own lifetime). The blob is driver/GPU specific: Vulkan
		* drivers validate its header and ignore it when it does not match, so
		* a stale file is harmless. The driver writes the file when it is
		* destroyed; Context::Driver::SavePipelineCache() persists it earlier
		* (for example after a level load that compiled many pipelines).
		*/
		std::string pipelineCachePath;

		/**
		* Requests an sRGB swapchain image, which makes the hardware encode the
		* shader output on write. Kept off by default: the engine's shaders encode
		* explicitly (the tone mapping pass applies the gamma curve) and the editor
		* UI (ImGui) authors its colours in sRGB, so an sRGB backbuffer would
		* encode them a second time - the picture comes out washed out. See
		* Driver::CreateSwapchain.
		*/
		bool srgbSwapchain = false;
	};
}
