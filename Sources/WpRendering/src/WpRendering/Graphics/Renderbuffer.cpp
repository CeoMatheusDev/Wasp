/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <format>

#include <WpDebug/Assertion.h>
#include <WpDebug/Logger.h>

#include <WpRendering/Context/Driver.h>
#include <WpRendering/Graphics/Renderbuffer.h>
#include <WpRendering/Utils/Conversions.h>
#include <WpRendering/Utils/VulkanResult.h>

namespace WpRendering::Graphics
{
	Renderbuffer::Renderbuffer() = default;

	Renderbuffer::~Renderbuffer()
	{
		Destroy();
	}

	void Renderbuffer::Destroy()
	{
		auto* driver = Context::Driver::GetInstance();
		if (!driver || driver->GetVkDevice() == VK_NULL_HANDLE)
			return;

		if (m_imageView != VK_NULL_HANDLE)
			vkDestroyImageView(driver->GetVkDevice(), m_imageView, nullptr);
		if (m_image != VK_NULL_HANDLE)
			vkDestroyImage(driver->GetVkDevice(), m_image, nullptr);

		/* The range goes back to the pool; the block itself stays reserved */
		driver->FreeMemory(m_allocation);

		m_imageView = VK_NULL_HANDLE;
		m_image = VK_NULL_HANDLE;
		m_allocation = Types::MemoryAllocation{};
		m_allocated = false;
	}

	void Renderbuffer::Allocate(uint32_t p_width, uint32_t p_height, Types::EInternalFormat p_format)
	{
		Destroy();

		m_width = p_width;
		m_height = p_height;
		m_format = p_format;
		m_vkFormat = Utils::ToVkFormat(p_format);

		auto* driver = Context::Driver::GetInstance();
		if (driver == nullptr)
		{
			WPLOG_ERROR("Graphics::Renderbuffer allocated without a driver.");
			return;
		}
		const auto device = driver->GetVkDevice();

		VkImageCreateInfo imageInfo{};
		imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		imageInfo.imageType = VK_IMAGE_TYPE_2D;
		imageInfo.format = m_vkFormat;
		imageInfo.extent = { p_width, p_height, 1 };
		imageInfo.mipLevels = 1;
		imageInfo.arrayLayers = 1;
		imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
		imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
		imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		if (!Utils::VulkanResult::Check(
			vkCreateImage(device, &imageInfo, nullptr, &m_image),
			"vkCreateImage",
			std::format("renderbuffer ({}x{})", p_width, p_height)))
		{
			// m_allocated stays false so IsValid() reports the failure
			return;
		}

		VkMemoryRequirements memReq{};
		vkGetImageMemoryRequirements(device, m_image, &memReq);

		m_allocation = driver->AllocateMemory(memReq, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, Types::EMemoryKind::IMAGE);

		if (!m_allocation.IsValid())
		{
			vkDestroyImage(device, m_image, nullptr);
			m_image = VK_NULL_HANDLE;
			return;
		}

		if (!Utils::VulkanResult::Check(
			vkBindImageMemory(device, m_image, m_allocation.memory, m_allocation.offset),
			"vkBindImageMemory",
			std::format("renderbuffer ({} bytes at offset {})", memReq.size, m_allocation.offset)))
		{
			driver->FreeMemory(m_allocation);
			m_allocation = Types::MemoryAllocation{};
			vkDestroyImage(device, m_image, nullptr);
			m_image = VK_NULL_HANDLE;
			return;
		}

		VkImageViewCreateInfo viewInfo{};
		viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewInfo.image = m_image;
		viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		viewInfo.format = m_vkFormat;
		viewInfo.subresourceRange.aspectMask = GetAspectMask();
		viewInfo.subresourceRange.baseMipLevel = 0;
		viewInfo.subresourceRange.levelCount = 1;
		viewInfo.subresourceRange.baseArrayLayer = 0;
		viewInfo.subresourceRange.layerCount = 1;

		if (!Utils::VulkanResult::Check(
			vkCreateImageView(device, &viewInfo, nullptr, &m_imageView),
			"vkCreateImageView",
			"renderbuffer"))
		{
			m_imageView = VK_NULL_HANDLE;
			return;
		}

		m_allocated = true;
	}

	bool Renderbuffer::IsValid() const
	{
		return m_allocated;
	}

	void Renderbuffer::Resize(uint32_t p_width, uint32_t p_height)
	{
		if (p_width == m_width && p_height == m_height)
			return;
		Allocate(p_width, p_height, m_format);
	}

	uint32_t Renderbuffer::GetWidth() const
	{
		return m_width;
	}

	uint32_t Renderbuffer::GetHeight() const
	{
		return m_height;
	}

	VkImage Renderbuffer::GetVkImage() const
	{
		return m_image;
	}

	VkImageView Renderbuffer::GetVkImageView() const
	{
		return m_imageView;
	}

	VkFormat Renderbuffer::GetVkFormat() const
	{
		return m_vkFormat;
	}

	uint32_t Renderbuffer::GetAspectMask() const
	{
		return Utils::GetFormatAspectMask(m_vkFormat);
	}
}
