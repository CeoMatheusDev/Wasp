/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <tracy/Tracy.hpp>

/* Tracy's Vulkan integration needs the Vulkan headers to be included first,
 * which is why it comes after <vulkan/vulkan.h>. It is included even when
 * Tracy is compiled out (it then only defines TracyVkCtx as void* and turns
 * every macro into a no-op), so the declarations below stay valid in Publish
 * builds. Its warnings are silenced because the engine builds with fatal
 * warnings and the header is third-party. */
#if defined(_MSC_VER)
#pragma warning(push, 0)
#elif defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#endif

#include <tracy/TracyVulkan.hpp>

#if defined(_MSC_VER)
#pragma warning(pop)
#elif defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace WpRendering::Utils
{
	/**
	* Registers the Tracy Vulkan context used by the GPU zones
	* @note Owned by the driver, which creates it after the logical device and
	* destroys it before releasing the device. Pass nullptr to forget it (no
	* GPU zone is recorded after that).
	* @param p_context
	*/
	void SetTracyVkContext(TracyVkCtx p_context);

	/**
	* Returns the registered Tracy Vulkan context (nullptr when GPU profiling is
	* not available, which is the case in Publish builds and on drivers whose
	* graphics queue has no timestamp support)
	*/
	TracyVkCtx GetTracyVkContext();

	/**
	* Returns the command buffer of the frame being recorded
	* @note Queried from the driver instead of cached, so it is always the
	* buffer the current zone has to record into. VK_NULL_HANDLE outside a frame
	* (there is no GPU work to measure then).
	*/
	VkCommandBuffer GetGpuProfilingCommandBuffer();

	/**
	* Returns true when a zone can be recorded right now
	* @note Used as the "active" argument of the zones: when false the zone
	* object costs nothing and, more importantly, never touches the (possibly
	* null) Tracy context
	*/
	bool IsGpuProfilingAvailable();

	/**
	* Hands the timestamps of the frame being recorded to Tracy and resets the
	* query range for the next frame
	* @note Must be called with the frame command buffer still recording, right
	* before vkEndCommandBuffer: Tracy records the reset of its query pool into
	* that same buffer
	* @param p_commandBuffer
	*/
	void CollectGpuProfiling(VkCommandBuffer p_commandBuffer);
}

/**
* Declares a measured section of GPU work
* @note The timestamps are written into the frame command buffer, so the zone
* must live inside the frame recording (render passes) to produce a result:
* outside it IsGpuProfilingAvailable() is false and only the CPU zone that
* usually sits next to it remains
* @note Keeps its own variable name (instead of TracyVkZone's) so it can live
* in the same scope as a ZoneScoped, which several call sites do
*/
#define TracyGpuZone(name) \
	TracyVkNamedZone(::WpRendering::Utils::GetTracyVkContext(), ___tracy_gpu_scoped_zone, \
		::WpRendering::Utils::GetGpuProfilingCommandBuffer(), name, ::WpRendering::Utils::IsGpuProfilingAvailable())
