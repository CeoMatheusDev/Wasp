/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <WpRendering/Types/EMemoryKind.h>
#include <WpRendering/Types/MemoryAllocation.h>

namespace WpRendering::Context
{
	/**
	* Sub-allocator for VkDeviceMemory.
	* @note Every GPU resource used to get its own vkAllocateMemory call, which
	* does not scale: drivers cap the number of live allocations
	* (VkPhysicalDeviceLimits::maxMemoryAllocationCount, 4096 on most of them),
	* and every call has a cost. The pool reserves a few large blocks per memory
	* type and hands out ranges inside them, so a scene with thousands of
	* materials and meshes uses a handful of allocations.
	* @note Blocks are per memory type and per Types::EMemoryKind, because
	* buffers and images may only be neighbours when separated by
	* bufferImageGranularity. Inside a block the ranges honour the alignment the
	* resource asked for (VkMemoryRequirements::alignment) and nothing else.
	* @note Host-visible blocks are mapped once, when they are created, and stay
	* mapped: an allocation reports its own pointer (block base + offset), so
	* writes need no vkMapMemory. This assumes the memory is HOST_COHERENT,
	* which is what every host-visible request in the engine asks for; a
	* non-coherent type is reported as a warning when it is used.
	* @note Fragmentation is handled the simple way: a request that fits no
	* free range of the existing blocks creates a new block, and a block that
	* becomes empty stays reserved for later reuse (releasing it would cause
	* exactly the repeated vkAllocateMemory calls the pool exists to avoid).
	* @note Not thread-safe: it is owned by the driver, which is used from the
	* render thread only (the same rule the rest of the driver follows).
	*/
	class DeviceMemoryPool final
	{
	public:
		/**
		* Creates the pool
		* @param p_device
		* @param p_physicalDevice (Used to read the memory types once)
		*/
		DeviceMemoryPool(VkDevice p_device, VkPhysicalDevice p_physicalDevice);

		/**
		* Releases every block created by the pool
		*/
		~DeviceMemoryPool();

		DeviceMemoryPool(const DeviceMemoryPool&) = delete;
		DeviceMemoryPool& operator=(const DeviceMemoryPool&) = delete;
		DeviceMemoryPool(DeviceMemoryPool&&) = delete;
		DeviceMemoryPool& operator=(DeviceMemoryPool&&) = delete;

		/**
		* Reserves a range for a resource
		* @param p_requirements (From vkGetBufferMemoryRequirements/vkGetImageMemoryRequirements)
		* @param p_properties (Memory properties the resource needs)
		* @param p_kind (Buffers and images never share a block)
		* @param p_alignment (Minimum alignment of the range, on top of the one
		* in p_requirements; 0 uses only the one the driver asked for)
		* @return The range, or an invalid allocation when the driver refused a
		* new block (the failing call is logged, the caller falls back to
		* reporting the resource as not allocated)
		*/
		Types::MemoryAllocation Allocate(
			const VkMemoryRequirements& p_requirements,
			VkMemoryPropertyFlags p_properties,
			Types::EMemoryKind p_kind,
			VkDeviceSize p_alignment = 0
		);

		/**
		* Gives a range back to its block
		* @param p_allocation (Allocation returned by Allocate)
		*/
		void Free(const Types::MemoryAllocation& p_allocation);

		/**
		* Releases every block (called by the driver before destroying the device)
		*/
		void Destroy();

		/**
		* Returns the number of live VkDeviceMemory blocks
		*/
		uint32_t GetBlockCount() const;

		/**
		* Returns the number of live sub-allocations
		*/
		uint32_t GetAllocationCount() const;

		/**
		* Returns the number of bytes handed out by the pool
		*/
		VkDeviceSize GetAllocatedBytes() const;

		/**
		* Returns the number of bytes reserved from the driver (blocks)
		*/
		VkDeviceSize GetReservedBytes() const;

		/**
		* Returns a one-line summary, for the driver initialization log
		*/
		std::string GetStats() const;

	private:
		struct SubAllocation
		{
			VkDeviceSize offset = 0;
			VkDeviceSize size = 0;
		};

		struct Block
		{
			VkDeviceMemory memory = VK_NULL_HANDLE;
			uint32_t typeIndex = 0;
			VkDeviceSize size = 0;
			void* mapped = nullptr;
			bool dedicated = false;
			Types::EMemoryKind kind = Types::EMemoryKind::BUFFER;
			/* Live ranges, kept sorted by offset: the free ranges are the gaps */
			std::vector<SubAllocation> live;
		};

		uint32_t FindMemoryTypeIndex(uint32_t p_typeFilter, VkMemoryPropertyFlags p_properties) const;
		bool FindFreeRange(const Block& p_block, VkDeviceSize p_size, VkDeviceSize p_alignment, VkDeviceSize& p_offset) const;
		Block* FindBlock(VkDeviceMemory p_memory);
		bool CreateBlock(Block*& p_block, uint32_t p_typeIndex, VkDeviceSize p_size, Types::EMemoryKind p_kind, bool p_hostVisible, bool p_dedicated);
		void DestroyBlock(Block& p_block);

	private:
		VkDevice m_device = VK_NULL_HANDLE;
		VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
		VkPhysicalDeviceMemoryProperties m_memoryProperties{};
		/* Reported once when a driver has no coherent host-visible type */
		mutable bool m_warnedAboutCoherence = false;
		std::vector<std::unique_ptr<Block>> m_blocks;
	};
}
