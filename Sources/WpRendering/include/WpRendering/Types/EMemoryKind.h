/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

namespace WpRendering::Types
{
	/**
	* What a block of device memory is used for.
	* @note Vulkan forbids putting a buffer sub-allocation and an image
	* sub-allocation next to each other unless they are separated by
	* VkPhysicalDeviceLimits::bufferImageGranularity bytes. Keeping buffers and
	* images in separate blocks removes that padding entirely, which is why the
	* allocator is told the kind of every request instead of guessing it from
	* the alignment: images usually need large alignments and buffers usually
	* need tiny ones, but the waking cost of the granularity is paid by the
	* neighbour, not by the allocation itself.
	*/
	enum class EMemoryKind : uint8_t
	{
		BUFFER	= 0,
		IMAGE	= 1
	};
}
