/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>

namespace WpRendering::Types
{
	/**
	* A sub-allocation of a VkDeviceMemory block.
	* @note Several GPU resources share one VkDeviceMemory (see
	* Context::DeviceMemoryPool), so an allocation is a range inside a block
	* and not a block of its own. Bind with vkBindBufferMemory/
	* vkBindImageMemory passing @ref offset, and never call vkFreeMemory on
	* @ref memory: give the whole struct back to the driver
	* (Context::Driver::FreeMemory), which knows when the block is empty.
	* @note @ref mapped is only set for host-visible allocations, and it already
	* points at @ref offset inside the block, so callers can write to it
	* directly. Blocks are mapped for their whole lifetime, which is why there
	* is no Map/Unmap pair here.
	*/
	struct MemoryAllocation
	{
		VkDeviceMemory memory = VK_NULL_HANDLE;
		VkDeviceSize offset = 0;
		VkDeviceSize size = 0;
		void* mapped = nullptr;
		uint32_t typeIndex = 0;

		/**
		* Returns true when the allocation refers to a block
		*/
		bool IsValid() const
		{
			return memory != VK_NULL_HANDLE;
		}
	};
}
