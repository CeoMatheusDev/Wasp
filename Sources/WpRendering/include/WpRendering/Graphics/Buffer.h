/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>

#include <WpRendering/Data/BufferMemoryRange.h>
#include <WpRendering/Types/EAccessSpecifier.h>
#include <WpRendering/Types/EBufferMemory.h>
#include <WpRendering/Types/EBufferType.h>
#include <WpRendering/Types/MemoryAllocation.h>

namespace WpRendering::Graphics
{
	/**
	* Represents a buffer, used to store data on the GPU.
	* @note Vulkan-backed replacement for the former Graphics::Buffer (OpenGL).
	* The memory domain is chosen at allocation time (see Types::EBufferMemory):
	* HOST_VISIBLE buffers are host-coherent and mapped for their whole
	* lifetime, so Upload() is a memcpy into mapped memory (safe because the
	* driver synchronizes frames); DEVICE_LOCAL buffers live in VRAM and
	* Upload() copies through a staging buffer (see
	* WpRendering::Context::Driver::UploadToDeviceLocalBuffer), which is meant
	* for data uploaded once, such as mesh geometry.
	* Binding a buffer as UNIFORM/SHADER_STORAGE with an index registers it
	* in the driver's global descriptor set (set = 1).
	*/
	class Buffer final
	{
	public:
		/**
		* Creates a buffer
		*/
		Buffer();

		/**
		* Destroys the buffer
		*/
		~Buffer();

		Buffer(const Buffer&) = delete;
		Buffer& operator=(const Buffer&) = delete;
		Buffer(Buffer&&) = delete;
		Buffer& operator=(Buffer&&) = delete;

		/**
		* Allocates memory for the buffer (re-allocates if already allocated)
		* @param p_size
		* @param p_usage (Access hint; kept from the OpenGL era and still unused)
		* @param p_memory (Where the buffer lives; see Types::EBufferMemory)
		* @param p_vkUsage (Vulkan usage flags; 0 lets the hint choose the legacy
		* "every usage" set, callers that know what they need should pass it)
		* @return The size of the allocated memory in bytes
		*/
		uint64_t Allocate(
			uint64_t p_size,
			Types::EAccessSpecifier p_usage = Types::EAccessSpecifier::STATIC_DRAW,
			Types::EBufferMemory p_memory = Types::EBufferMemory::HOST_VISIBLE,
			VkBufferUsageFlags p_vkUsage = 0
		);

		/**
		* Uploads data to the buffer
		* @note Host-visible buffers take a memcpy; device-local buffers copy
		* through a staging buffer, so they should only be written when the
		* contents really change (the whole upload is a GPU copy per call)
		* @param p_data
		* @param p_range
		*/
		void Upload(const void* p_data, std::optional<Data::BufferMemoryRange> p_range = std::nullopt);

		/**
		* Returns true if the buffer is valid (properly allocated)
		*/
		bool IsValid() const;

		/**
		* Returns true if the buffer is empty
		*/
		bool IsEmpty() const;

		/**
		* Returns the size of the allocated buffer in bytes
		*/
		uint64_t GetSize() const;

		/**
		* Returns the memory domain requested at allocation time (Host-visible
		* when the buffer was never allocated)
		*/
		Types::EBufferMemory GetMemory() const;

		/**
		* Binds the buffer as a global shader resource
		* @param p_type Type of the buffer to bind
		* @param p_index (Optional) Global descriptor binding to register the buffer at.
		* Resources like the engine UBO (binding 0), lights SSBO (binding 8) and
		* skinning SSBO (binding 9) use this. Vertex/index buffers don't need it.
		*/
		void Bind(
			Types::EBufferType p_type,
			std::optional<uint32_t> p_index = std::nullopt
		);

		/**
		* Unbinds the buffer (clears its global descriptor binding, if any)
		*/
		void Unbind();

		/**
		* Returns the Vulkan buffer handle
		*/
		VkBuffer GetVkBuffer() const;

	private:
		void Destroy();

	private:
		VkBuffer m_buffer = VK_NULL_HANDLE;
		/* Range of a block shared with other buffers (see
		 * Context::DeviceMemoryPool); m_allocation.mapped is where Upload()
		 * writes for host-visible buffers */
		Types::MemoryAllocation m_allocation;
		uint64_t m_allocatedBytes = 0;
		Types::EBufferMemory m_memoryDomain = Types::EBufferMemory::HOST_VISIBLE;
		std::optional<Types::EBufferType> m_boundAs = std::nullopt;
		std::optional<uint32_t> m_bindIndex = std::nullopt;
	};
}
