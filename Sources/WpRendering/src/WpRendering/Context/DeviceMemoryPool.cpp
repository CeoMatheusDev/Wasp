/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <format>

#include <WpDebug/Logger.h>

#include <WpRendering/Context/DeviceMemoryPool.h>
#include <WpRendering/Utils/VulkanResult.h>

namespace
{
	/* Block sizes: big enough that a normal level needs a couple of blocks per
	 * memory type, small enough that a small game does not reserve 256MB just
	 * to draw a cube */
	constexpr VkDeviceSize kBufferBlockSize = 8ull * 1024 * 1024;
	constexpr VkDeviceSize kImageBlockSize = 32ull * 1024 * 1024;

	/* Requests above these get a block of their own: putting a 40MB mesh into
	 * the shared block would leave the rest of it unusable for anything else
	 * smaller than the remaining space */
	constexpr VkDeviceSize kBufferDedicatedThreshold = 2ull * 1024 * 1024;
	constexpr VkDeviceSize kImageDedicatedThreshold = 8ull * 1024 * 1024;

	VkDeviceSize AlignUp(VkDeviceSize p_value, VkDeviceSize p_alignment)
	{
		if (p_alignment <= 1)
			return p_value;

		const VkDeviceSize remainder = p_value % p_alignment;
		return remainder == 0 ? p_value : p_value + (p_alignment - remainder);
	}
}

WpRendering::Context::DeviceMemoryPool::DeviceMemoryPool(VkDevice p_device, VkPhysicalDevice p_physicalDevice) :
	m_device(p_device),
	m_physicalDevice(p_physicalDevice)
{
	if (m_physicalDevice != VK_NULL_HANDLE)
		vkGetPhysicalDeviceMemoryProperties(m_physicalDevice, &m_memoryProperties);

	if (m_device != VK_NULL_HANDLE)
	{
		VkPhysicalDeviceProperties properties{};
		vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);

		WPLOG_INFO(std::format("\tDevice memory => {} types, {} live allocations allowed",
			m_memoryProperties.memoryTypeCount, properties.limits.maxMemoryAllocationCount));
	}
}

WpRendering::Context::DeviceMemoryPool::~DeviceMemoryPool()
{
	Destroy();
}

uint32_t WpRendering::Context::DeviceMemoryPool::FindMemoryTypeIndex(uint32_t p_typeFilter, VkMemoryPropertyFlags p_properties) const
{
	for (uint32_t i = 0; i < m_memoryProperties.memoryTypeCount; ++i)
	{
		if ((p_typeFilter & (1u << i)) && (m_memoryProperties.memoryTypes[i].propertyFlags & p_properties) == p_properties)
			return i;
	}

	/* Host-visible without the coherent bit would need vkFlushMappedMemoryRanges
	 * after every write, which the allocations do not do: it only happens on
	 * drivers that expose no coherent host-visible type, and it is reported
	 * once so the limitation is visible in the log */
	if ((p_properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0)
	{
		for (uint32_t i = 0; i < m_memoryProperties.memoryTypeCount; ++i)
		{
			if ((p_typeFilter & (1u << i)) && (m_memoryProperties.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT))
			{
				if (!m_warnedAboutCoherence)
				{
					WPLOG_WARNING("No host-coherent memory type available: host-visible blocks are not coherent, writes may not reach the GPU as soon as they are made");
					m_warnedAboutCoherence = true;
				}

				return i;
			}
		}
	}

	WPLOG_ERROR(std::format("No Vulkan memory type matches the requested properties (filter 0x{:x}, properties {})",
		p_typeFilter, static_cast<uint32_t>(p_properties)));

	return 0;
}

bool WpRendering::Context::DeviceMemoryPool::FindFreeRange(
	const Block& p_block,
	VkDeviceSize p_size,
	VkDeviceSize p_alignment,
	VkDeviceSize& p_offset
) const
{
	/* The live ranges are sorted, so the free ranges are the gaps between
	 * them plus the tail; first fit is enough, the ranges are few */
	VkDeviceSize cursor = 0;

	for (const SubAllocation& sub : p_block.live)
	{
		const VkDeviceSize aligned = AlignUp(cursor, p_alignment);

		if (aligned <= sub.offset && p_size <= sub.offset - aligned)
		{
			p_offset = aligned;
			return true;
		}

		cursor = sub.offset + sub.size;
	}

	const VkDeviceSize aligned = AlignUp(cursor, p_alignment);

	if (aligned <= p_block.size && p_size <= p_block.size - aligned)
	{
		p_offset = aligned;
		return true;
	}

	return false;
}

bool WpRendering::Context::DeviceMemoryPool::CreateBlock(
	Block*& p_block,
	uint32_t p_typeIndex,
	VkDeviceSize p_size,
	Types::EMemoryKind p_kind,
	bool p_hostVisible,
	bool p_dedicated
)
{
	auto block = std::make_unique<Block>();
	block->typeIndex = p_typeIndex;
	block->kind = p_kind;
	block->size = p_size;
	block->dedicated = p_dedicated;

	VkMemoryAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocInfo.allocationSize = p_size;
	allocInfo.memoryTypeIndex = p_typeIndex;

	if (!Utils::VulkanResult::Check(
		vkAllocateMemory(m_device, &allocInfo, nullptr, &block->memory),
		"vkAllocateMemory",
		std::format("{} bytes (type {}, {})", p_size, p_typeIndex,
			p_kind == Types::EMemoryKind::BUFFER ? "buffers" : "images")))
	{
		block->memory = VK_NULL_HANDLE;
		return false;
	}

	if (p_hostVisible)
	{
		/* Mapped for the whole lifetime of the block: allocations report a
		 * pointer inside it, so nothing is ever mapped or unmapped again */
		if (!Utils::VulkanResult::Check(
			vkMapMemory(m_device, block->memory, 0, p_size, 0, &block->mapped),
			"vkMapMemory",
			std::format("{} bytes", p_size)))
		{
			block->mapped = nullptr;
			vkFreeMemory(m_device, block->memory, nullptr);
			block->memory = VK_NULL_HANDLE;
			return false;
		}
	}

	p_block = block.get();
	m_blocks.push_back(std::move(block));

	return true;
}

WpRendering::Types::MemoryAllocation WpRendering::Context::DeviceMemoryPool::Allocate(
	const VkMemoryRequirements& p_requirements,
	VkMemoryPropertyFlags p_properties,
	Types::EMemoryKind p_kind,
	VkDeviceSize p_alignment
)
{
	Types::MemoryAllocation allocation;

	if (m_device == VK_NULL_HANDLE || p_requirements.size == 0)
		return allocation;

	const uint32_t typeIndex = FindMemoryTypeIndex(p_requirements.memoryTypeBits, p_properties);
	const bool hostVisible = (p_properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0;
	/* The driver's alignment is a hard requirement; a caller that knows the
	 * resource will be addressed through a descriptor (uniform/storage buffer)
	 * asks for the stricter one it needs */
	const VkDeviceSize alignment = std::max(
		p_requirements.alignment > 0 ? p_requirements.alignment : 1,
		p_alignment > 1 ? p_alignment : 1);
	const VkDeviceSize size = p_requirements.size;
	const VkDeviceSize blockSize = (p_kind == Types::EMemoryKind::BUFFER) ? kBufferBlockSize : kImageBlockSize;
	const VkDeviceSize dedicatedThreshold = (p_kind == Types::EMemoryKind::BUFFER) ?
		kBufferDedicatedThreshold : kImageDedicatedThreshold;

	Block* target = nullptr;
	VkDeviceSize offset = 0;

	if (size <= dedicatedThreshold)
	{
		for (const auto& block : m_blocks)
		{
			if (block->dedicated || block->typeIndex != typeIndex || block->kind != p_kind)
				continue;

			if (FindFreeRange(*block, size, alignment, offset))
			{
				target = block.get();
				break;
			}
		}
	}

	if (target == nullptr)
	{
		const bool dedicated = size > dedicatedThreshold;
		const VkDeviceSize newBlockSize = dedicated ? size : std::max(blockSize, size);

		if (!CreateBlock(target, typeIndex, newBlockSize, p_kind, hostVisible, dedicated))
			return allocation;

		/* A brand new block has no live ranges: the allocation goes first */
		offset = 0;
	}

	allocation.memory = target->memory;
	allocation.offset = offset;
	allocation.size = size;
	allocation.typeIndex = typeIndex;
	allocation.mapped = target->mapped != nullptr ?
		static_cast<char*>(target->mapped) + offset : nullptr;

	target->live.push_back(SubAllocation{ offset, size });
	std::sort(target->live.begin(), target->live.end(),
		[](const SubAllocation& p_left, const SubAllocation& p_right) { return p_left.offset < p_right.offset; });

	return allocation;
}

WpRendering::Context::DeviceMemoryPool::Block* WpRendering::Context::DeviceMemoryPool::FindBlock(VkDeviceMemory p_memory)
{
	for (const auto& block : m_blocks)
	{
		if (block->memory == p_memory)
			return block.get();
	}

	return nullptr;
}

void WpRendering::Context::DeviceMemoryPool::Free(const Types::MemoryAllocation& p_allocation)
{
	if (!p_allocation.IsValid())
		return;

	Block* block = FindBlock(p_allocation.memory);

	if (block == nullptr)
		return;

	auto it = std::find_if(block->live.begin(), block->live.end(),
		[&p_allocation](const SubAllocation& p_sub)
		{
			return p_sub.offset == p_allocation.offset && p_sub.size == p_allocation.size;
		});

	if (it == block->live.end())
	{
		/* Freeing the same range twice, or a range that belongs to another
		 * block: dropping it is safer than corrupting the free list */
		WPLOG_WARNING(std::format("DeviceMemoryPool: unknown allocation (offset {}, size {}) offered for release",
			p_allocation.offset, p_allocation.size));
		return;
	}

	block->live.erase(it);

	if (!block->dedicated || !block->live.empty())
		return;

	/* A dedicated block exists for this one resource: it goes away with it */
	for (auto it2 = m_blocks.begin(); it2 != m_blocks.end(); ++it2)
	{
		if (it2->get() == block)
		{
			DestroyBlock(**it2);
			m_blocks.erase(it2);
			break;
		}
	}
}

void WpRendering::Context::DeviceMemoryPool::DestroyBlock(Block& p_block)
{
	if (p_block.mapped != nullptr)
	{
		vkUnmapMemory(m_device, p_block.memory);
		p_block.mapped = nullptr;
	}

	if (p_block.memory != VK_NULL_HANDLE)
	{
		vkFreeMemory(m_device, p_block.memory, nullptr);
		p_block.memory = VK_NULL_HANDLE;
	}

	p_block.live.clear();
}

void WpRendering::Context::DeviceMemoryPool::Destroy()
{
	if (m_device == VK_NULL_HANDLE)
	{
		m_blocks.clear();
		return;
	}

	for (auto& block : m_blocks)
		DestroyBlock(*block);

	m_blocks.clear();
}

uint32_t WpRendering::Context::DeviceMemoryPool::GetBlockCount() const
{
	return static_cast<uint32_t>(m_blocks.size());
}

uint32_t WpRendering::Context::DeviceMemoryPool::GetAllocationCount() const
{
	uint32_t count = 0;

	for (const auto& block : m_blocks)
		count += static_cast<uint32_t>(block->live.size());

	return count;
}

VkDeviceSize WpRendering::Context::DeviceMemoryPool::GetAllocatedBytes() const
{
	VkDeviceSize bytes = 0;

	for (const auto& block : m_blocks)
	{
		for (const SubAllocation& sub : block->live)
			bytes += sub.size;
	}

	return bytes;
}

VkDeviceSize WpRendering::Context::DeviceMemoryPool::GetReservedBytes() const
{
	VkDeviceSize bytes = 0;

	for (const auto& block : m_blocks)
		bytes += block->size;

	return bytes;
}

std::string WpRendering::Context::DeviceMemoryPool::GetStats() const
{
	return std::format("{} blocks, {} allocations, {} KiB used of {} KiB reserved",
		GetBlockCount(), GetAllocationCount(),
		GetAllocatedBytes() / 1024, GetReservedBytes() / 1024);
}
