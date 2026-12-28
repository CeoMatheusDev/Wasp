/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <functional>
#include <vector>

#include <vulkan/vulkan.h>

#include <WpMaths/FVector4.h>

#include <WpRendering/Data/PipelineState.h>
#include <WpRendering/Graphics/VertexArray.h>
#include <WpRendering/Resources/IMesh.h>
#include <WpRendering/Settings/DriverSettings.h>
#include <WpRendering/Types/EMemoryKind.h>
#include <WpRendering/Types/EPrimitiveMode.h>
#include <WpRendering/Types/MemoryAllocation.h>

namespace WpRendering::Graphics
{
	class Buffer;
	class Framebuffer;
	class ShaderProgram;
	class Texture;
}

namespace WpRendering::Context
{
	class DeviceMemoryPool;

	/**
	* Handles the lifecycle of the underlying graphics context
	* @note Vulkan implementation (replaces the former OpenGL/BareGL driver).
	*
	* Frame model: frames are recorded lazily. The first operation that
	* needs the command buffer (draw, blit, render target binding...)
	* acquires the swapchain image and begins recording. OnFrameCompleted()
	* ends the command buffer, submits it and presents the swapchain image.
	* Two frames are in flight; per-frame resources (material UBOs and
	* global buffers) are triple-buffered by the driver slot index.
	*/
	class Driver final
	{
	public:
		static constexpr uint32_t kFramesInFlight = 2;
		static constexpr uint32_t kGlobalBindingEngineUBO = 0;
		static constexpr uint32_t kGlobalBindingReflectionUBO = 1;
		static constexpr uint32_t kGlobalBindingLightsSSBO = 8;
		static constexpr uint32_t kGlobalBindingSkinningSSBO = 9;

		/**
		* Creates the driver
		* @param p_driverSettings
		*/
		Driver(const Settings::DriverSettings& p_driverSettings);

		/**
		* Destroy the driver
		*/
		~Driver();

		Driver(const Driver&) = delete;
		Driver& operator=(const Driver&) = delete;

		/**
		* Returns the unique driver instance (resources are created through it)
		*/
		static Driver* GetInstance();

		/**
		* Notifies the driver that the frame is finished (submit + present)
		*/
		void OnFrameCompleted();

		/**
		* Set the viewport
		* @param p_x
		* @param p_y
		* @param p_width
		* @param p_height
		*/
		void SetViewport(
			uint32_t p_x,
			uint32_t p_y,
			uint32_t p_width,
			uint32_t p_height
		);

		/**
		* Clear the screen using the previously defined clear color
		* @param p_colorBuffer
		* @param p_depthBuffer
		* @param p_stencilBuffer
		* @param p_color
		*/
		void Clear(
			bool p_colorBuffer,
			bool p_depthBuffer,
			bool p_stencilBuffer,
			const WpMaths::FVector4& p_color = WpMaths::FVector4::Zero
		);

		/**
		* Draw a mesh with the currently bound material program.
		* The program and material descriptor set are set by Material::Bind.
		* @param p_pso
		* @param p_mesh
		* @param p_primitiveMode
		* @param p_instances
		*/
		void Draw(
			Data::PipelineState p_pso,
			const Resources::IMesh& p_mesh,
			Types::EPrimitiveMode p_primitiveMode = Types::EPrimitiveMode::TRIANGLES,
			uint32_t p_instances = 1
		);

		/**
		* Create a pipeline state from the default state
		*/
		Data::PipelineState CreatePipelineState() const;

		/**
		* Returns the vendor
		*/
		std::string_view GetVendor() const;

		/**
		* Returns details about the current rendering hardware
		*/
		std::string_view GetHardware() const;

		/**
		* Writes the pipeline cache to the file configured in
		* DriverSettings::pipelineCachePath
		* @note The destructor calls it automatically after awaiting the device,
		* so this overload is only needed to persist the cache earlier (for
		* example once a level load has compiled many pipelines). Writing it is
		* what makes the next run skip that compilation. Does nothing (returns
		* false) when no path was configured or when vkGetPipelineCacheData
		* fails.
		* @return true when the file was written
		*/
		bool SavePipelineCache() const;

		/**
		* Writes the pipeline cache to the given file (parent folders are created)
		* @param p_filePath
		* @return true when the file was written
		*/
		bool SavePipelineCache(const std::string& p_filePath) const;

		/**
		* Returns the current graphics API version
		*/
		std::string_view GetVersion() const;

		/**
		* Returns details about the current shading language version
		*/
		std::string_view GetShadingLanguageVersion() const;

		/* ------------------------------------------------------------------ */
		/* Vulkan accessors (used by graphics resources, materials and WpUI)   */
		/* ------------------------------------------------------------------ */

		VkInstance GetVkInstance() const;
		VkPhysicalDevice GetVkPhysicalDevice() const;
		VkDevice GetVkDevice() const;
		VkQueue GetVkQueue() const;
		uint32_t GetQueueFamily() const;
		VkDescriptorPool GetDescriptorPool() const;
		VkDescriptorSetLayout GetGlobalSetLayout() const;
		VkFormat GetSwapchainFormat() const;
		VkExtent2D GetSwapchainExtent() const;
		uint32_t GetSwapchainImageCount() const;
		uint32_t GetCurrentFrameIndex() const;

		/**
		* Returns true when the device exposes and was created with the
		* samplerAnisotropy feature
		*/
		bool IsAnisotropicFilteringAvailable() const;

		/**
		* Returns the maximum anisotropy the device accepts (1 when the feature
		* is not available), the upper bound for TextureDesc::anisotropyLevel
		*/
		float GetMaxSamplerAnisotropy() const;
		bool IsFrameRecording() const;

		/**
		* Returns the command buffer of the frame being recorded
		* @note Unlike GetCommandBuffer() it never begins a frame: it is what the
		* GPU profiling zones need, and they must not have that side effect
		* @return VK_NULL_HANDLE when no frame is being recorded
		*/
		VkCommandBuffer GetRecordingCommandBuffer() const;

		/**
		* Returns a valid command buffer, beginning the frame lazily if needed.
		* @return VK_NULL_HANDLE if the surface has no size (minimized window)
		*/
		VkCommandBuffer GetCommandBuffer();

		/**
		* Ends the current render pass if one is open
		*/
		void EndCurrentRenderPass();

		/**
		* Ensures a render pass is begun for the current render target
		* (the bound framebuffer, or the swapchain backbuffer).
		*/
		void EnsureRenderPassStarted();

		/**
		* Sets the current render target (called by Framebuffer::Bind)
		*/
		void SetRenderTarget(Graphics::Framebuffer* p_framebuffer);

		/**
		* Clears the current render target (called by Framebuffer::Unbind)
		*/
		void ClearRenderTarget(Graphics::Framebuffer* p_framebuffer);

		/**
		* Returns the currently bound render target (nullptr for the backbuffer)
		*/
		Graphics::Framebuffer* GetRenderTarget() const;

		/**
		* Returns the render pass compatible with the swapchain backbuffer
		*/
		VkRenderPass GetBackbufferRenderPass();

		/**
		* Returns the current swapchain image view (valid while a frame is recording)
		*/
		VkImageView GetCurrentBackbufferView();

		/**
		* Blits a framebuffer color attachment to the swapchain backbuffer
		*/
		void BlitFramebufferToBackbuffer(Graphics::Framebuffer& p_framebuffer);

		/**
		* Submits the current frame command buffer early and waits for it.
		* Used by readbacks (picking). Recording resumes afterwards.
		*/
		void SubmitAndWait();

		/**
		* Records a one-time command buffer submission (uploads, mips...)
		* when no frame is being recorded. Outside a frame, the submission
		* is executed and waited on immediately.
		* @param p_recorder Function receiving the command buffer to record into
		*/
		void ExecuteOneTimeCommands(const std::function<void(VkCommandBuffer)>& p_recorder);

		/**
		* Returns the command buffer to record into when a frame is being
		* recorded.
		* @param p_isRecordingFrame Set to true when the returned buffer belongs
		* to the frame currently being recorded (false when no frame is in
		* flight, in which case VK_NULL_HANDLE is returned)
		* @note When a frame command buffer is returned, the caller must not
		* submit it; when no frame is in flight, ExecuteOneTimeCommands should
		* be used instead.
		*/
		VkCommandBuffer GetRecordCommandBuffer(bool& p_isRecordingFrame);

		/**
		* Finds a memory type index matching the given type filter and properties
		*/
		uint32_t FindMemoryType(uint32_t p_typeFilter, VkMemoryPropertyFlags p_properties) const;

		/**
		* Reserves device memory for a resource
		* @note The memory comes from a block shared with other resources (see
		* DeviceMemoryPool), so bind with the returned offset and release it
		* through FreeMemory instead of calling vkFreeMemory.
		* @param p_requirements (From vkGetBufferMemoryRequirements/vkGetImageMemoryRequirements)
		* @param p_properties
		* @param p_kind
		* @param p_alignment (Minimum alignment of the range, on top of the one
		* in p_requirements; 0 uses only the one the driver asked for)
		* @return The sub-allocation, invalid when the driver refused a new block
		*/
		Types::MemoryAllocation AllocateMemory(
			const VkMemoryRequirements& p_requirements,
			VkMemoryPropertyFlags p_properties,
			Types::EMemoryKind p_kind,
			VkDeviceSize p_alignment = 0
		);

		/**
		* Releases a sub-allocation obtained through AllocateMemory
		* @param p_allocation
		*/
		void FreeMemory(const Types::MemoryAllocation& p_allocation);

		/**
		* Creates a host-visible buffer (mapped for its whole lifetime)
		* @param p_size
		* @param p_usage
		* @param p_buffer Out buffer handle
		* @param p_allocation Out memory sub-allocation (its @ref
		* Types::MemoryAllocation::mapped pointer is where the data goes)
		*/
		void CreateHostVisibleBuffer(
			VkDeviceSize p_size,
			VkBufferUsageFlags p_usage,
			VkBuffer& p_buffer,
			Types::MemoryAllocation& p_allocation
		);

		/**
		* Creates a device-local (VRAM) buffer
		* @note Device-local memory cannot be mapped: write to it through
		* UploadToDeviceLocalBuffer, which copies from a staging buffer
		* @param p_size
		* @param p_usage (Must contain VK_BUFFER_USAGE_TRANSFER_DST_BIT to be writable)
		* @param p_buffer Out buffer handle
		* @param p_allocation Out memory sub-allocation
		*/
		void CreateDeviceLocalBuffer(
			VkDeviceSize p_size,
			VkBufferUsageFlags p_usage,
			VkBuffer& p_buffer,
			Types::MemoryAllocation& p_allocation
		);

		/**
		* Copies CPU data into a device-local buffer through a staging buffer,
		* recording the copy and the barrier that makes it visible
		* @note Outside a frame the copy is submitted in a one-time command buffer
		* and waited on. Inside a frame it is recorded into the frame command
		* buffer, and the staging buffer is retired once that frame is done.
		* @param p_target (Device-local buffer, created with TRANSFER_DST usage)
		* @param p_data
		* @param p_size
		* @param p_offset
		*/
		void UploadToDeviceLocalBuffer(
			VkBuffer p_target,
			const void* p_data,
			VkDeviceSize p_size,
			VkDeviceSize p_offset = 0
		);

		/**
		* Uploads (per-frame-slot) data to a global shader resource binding
		* (set = 1). The buffer is triple-buffered and the current slot's
		* descriptor set is updated.
		* @param p_binding Global descriptor binding (see kGlobalBinding*)
		* @param p_type VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER or _STORAGE_BUFFER
		* @param p_data
		* @param p_size
		*/
		void UploadGlobalBuffer(
			uint32_t p_binding,
			VkDescriptorType p_type,
			const void* p_data,
			uint64_t p_size
		);

		/**
		* Registers a persistent graphics buffer as a global shader resource
		* (single buffer, written into every frame slot's descriptor set).
		* @note Prefer UploadGlobalBuffer for per-frame data.
		*/
		void RegisterGlobalBuffer(uint32_t p_binding, VkDescriptorType p_type, Graphics::Buffer* p_buffer);
		void UnregisterGlobalBuffer(uint32_t p_binding, Graphics::Buffer* p_buffer);

		/**
		* Registers a texture so it can be retrieved by ID (UI widgets
		* resolve rendering texture IDs through this registry).
		* Called by the Texture constructor / destructor.
		*/
		void RegisterTexture(Graphics::Texture* p_texture);
		void UnregisterTexture(Graphics::Texture* p_texture);
		Graphics::Texture* GetTextureByID(uint32_t p_id) const;

		/**
		* Defers the destruction of Vulkan objects (buffer, image, memory...)
		* until the GPU is guaranteed to be done with the frames that may
		* still reference them. The callable runs on the thread calling
		* BeginFrame (or in the Driver destructor).
		* @param p_destroy
		*/
		void RetireResource(std::function<void()> p_destroy);

		/**
		* Binds global (set 1) and material (set 0) descriptor sets for the
		* currently active program. Called by Draw().
		*/
		void BindDescriptorSets(VkCommandBuffer p_cmd, Graphics::ShaderProgram* p_program, VkDescriptorSet p_materialSet);

		/**
		* Sets the program and material descriptor set used by subsequent Draw calls.
		* Called by Material::Bind.
		*/
		void SetActiveProgram(Graphics::ShaderProgram* p_program, VkDescriptorSet p_materialSet);

		/**
		* Creates (or returns a cached) render pass for framebuffer attachments.
		* @param p_colorFormat VK_FORMAT_UNDEFINED for no color attachment
		* @param p_depthFormat VK_FORMAT_UNDEFINED for no depth attachment
		*/
		VkRenderPass CreateFramebufferRenderPass(VkFormat p_colorFormat, VkFormat p_depthFormat);

		/**
		* Records an image layout transition barrier between two layouts.
		*/
		void TransitionImage(
			VkCommandBuffer p_cmd,
			VkImage p_image,
			VkImageLayout p_oldLayout,
			VkImageLayout p_newLayout,
			VkImageAspectFlags p_aspectMask,
			uint32_t p_mipLevels,
			uint32_t p_layerCount
		);

		static VkAccessFlags GetSrcAccessMask(VkImageLayout p_layout);
		static VkAccessFlags GetDstAccessMask(VkImageLayout p_layout);
		static VkPipelineStageFlags GetSrcStage(VkImageLayout p_layout);
		static VkPipelineStageFlags GetDstStage(VkImageLayout p_layout);

	private:
		/* Creation steps return false when a Vulkan call fails. Failures are
		 * always logged (Debug and Release); the driver never continues with
		 * handles that were not created. */
		bool CreateInstance(const Settings::DriverSettings& p_settings);
		bool PickPhysicalDevice();
		bool CreateLogicalDevice();
		bool CreateSwapchain();
		void DestroySwapchain();
		bool CreateCommandRecorders();
		bool CreateDescriptorPools();
		bool CreateGlobalDescriptorSets();
		void DestroyPipelines();
		bool CreatePipelineCache();
		void DestroyPipelineCache();
		bool CreateMemoryPool();
		void DestroyMemoryPool();
		bool CreateGpuProfiler();
		void DestroyGpuProfiler();
		VkDeviceSize GetDescriptorAlignment(VkBufferUsageFlags p_usage) const;
		bool BeginFrameIfNeeded();
		void RecreateSwapchainIfNeeded();
		VkPipeline GetOrCreatePipeline(
			Graphics::ShaderProgram& p_program,
			const Data::PipelineState& p_pso,
			const Graphics::VertexArray& p_vertexArray,
			Types::EPrimitiveMode p_primitiveMode,
			VkRenderPass p_renderPass
		);
		void ApplyPendingClears(VkCommandBuffer p_cmd, const Graphics::Framebuffer* p_target);
		void ApplyViewportAndScissor(VkCommandBuffer p_cmd, VkExtent2D p_extent);
		VkImageLayout GetSwapchainTrackedLayout() const;
		void SetSwapchainTrackedLayout(VkImageLayout p_layout);

	private:
		struct FrameSlot
		{
			VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
			VkSemaphore imageAvailable = VK_NULL_HANDLE;
			VkSemaphore renderFinished = VK_NULL_HANDLE;
			VkFence fence = VK_NULL_HANDLE;
		};

		struct GlobalBinding
		{
			VkDescriptorType type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

			// Per-slot ring buffers used by UploadGlobalBuffer. Uploads are
			// packed back to back (bump allocator, each one aligned to the
			// descriptor alignment) and selected through dynamic offsets, so a
			// frame only pays for the bytes it actually uploads instead of for
			// a fixed number of regions per slot
			std::array<VkBuffer, kFramesInFlight> slotBuffers{};
			std::array<Types::MemoryAllocation, kFramesInFlight> slotAllocations{};
			std::array<VkDeviceSize, kFramesInFlight> slotSizes{}; // bytes reserved per slot
			std::array<VkDeviceSize, kFramesInFlight> slotCursors{}; // bytes used by the current frame
			std::array<uint32_t, kFramesInFlight> slotUploads{}; // uploads placed in the current frame
			// Offset of the most recent upload: what BindDescriptorSets passes
			// as the dynamic offset of this binding
			std::array<VkDeviceSize, kFramesInFlight> currentOffsets{};
			// Window every draw reads through its dynamic offset (biggest
			// payload of this binding so far, aligned)
			VkDeviceSize range = 0;
			// Slot size to allocate next (grows when a frame runs out of room)
			VkDeviceSize requestedSize = 0;
			// Growth requested mid-frame, applied when the next frame starts
			VkDeviceSize requestedRange = 0;
			// One warning per frame, not one per skipped upload
			bool exhaustedThisFrame = false;

			// Persistent buffer registered through RegisterGlobalBuffer
			Graphics::Buffer* persistentBuffer = nullptr;
		};

		/* Ring helpers (declared here because they take GlobalBinding) */
		VkDeviceSize GetGlobalBindingAlignment(VkDescriptorType p_type) const;
		bool CreateGlobalRing(uint32_t p_binding, GlobalBinding& p_globalBinding, uint32_t p_slot, VkDescriptorType p_type);
		void DestroyGlobalRing(GlobalBinding& p_globalBinding, uint32_t p_slot);

		struct PendingDestroy
		{
			std::function<void()> destroy;
			uint32_t framesLeft = 0;
		};

		Settings::DriverSettings m_settings;
		WpWindowing::Window* m_window = nullptr;

		VkInstance m_instance = VK_NULL_HANDLE;
		VkDebugUtilsMessengerEXT m_debugMessenger = VK_NULL_HANDLE;
		VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
		VkDevice m_device = VK_NULL_HANDLE;
		VkQueue m_queue = VK_NULL_HANDLE;
		uint32_t m_queueFamily = 0;
		VkSurfaceKHR m_surface = VK_NULL_HANDLE;

		VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
		/* UNORM by default: the render chain encodes the frame itself (the tone
		 * mapping pass / the gamma encode fallback), so the backbuffer must not
		 * convert. See Driver::CreateSwapchain and DriverSettings::srgbSwapchain. */
		VkFormat m_swapchainFormat = VK_FORMAT_B8G8R8A8_UNORM;
		VkExtent2D m_swapchainExtent{};
		std::vector<VkImage> m_swapchainImages;
		std::vector<VkImageView> m_swapchainImageViews;
		std::vector<VkFramebuffer> m_backbufferFramebuffers;
		/* Tracked layout of each swapchain image (same order as
		 * m_swapchainImages). Images are acquired in varying order, so a
		 * single tracked layout would describe the wrong image after a
		 * present: barriers must use the layout of the image they target. */
		std::vector<VkImageLayout> m_swapchainLayouts;
		VkRenderPass m_backbufferRenderPass = VK_NULL_HANDLE;

		VkCommandPool m_commandPool = VK_NULL_HANDLE;
		VkCommandPool m_oneTimePool = VK_NULL_HANDLE;
		std::array<FrameSlot, kFramesInFlight> m_frames;
		uint32_t m_currentFrame = 0;
		uint32_t m_swapchainImageIndex = 0;
		bool m_frameRecording = false;
		bool m_frameSubmitted = false;
		/* Set when the GPU can no longer be used safely at runtime (e.g. a
		 * failed vkQueueSubmit left a frame fence unsignalled): no further
		 * frames are recorded instead of blocking or reusing invalid state.
		 * Recoverable failures (e.g. a swapchain recreation) are retried
		 * instead of latching this flag. */
		bool m_gpuFailure = false;

		VkDescriptorPool m_descriptorPool = VK_NULL_HANDLE;
		VkDescriptorSetLayout m_globalSetLayout = VK_NULL_HANDLE;
		VkPipelineLayout m_sharedPipelineLayout = VK_NULL_HANDLE;
		std::array<VkDescriptorSet, kFramesInFlight> m_globalDescriptorSets{};
		std::unordered_map<uint32_t, GlobalBinding> m_globalBindings;

		std::unordered_map<uint32_t, Graphics::Texture*> m_texturesById;
		std::vector<PendingDestroy> m_pendingDestroys;
		VkDeviceSize m_minUniformBufferOffsetAlignment = 256;
		VkDeviceSize m_minStorageBufferOffsetAlignment = 32;
		bool m_anisotropicFilteringEnabled = false;
		float m_maxSamplerAnisotropy = 1.0f;
		/* Queried once at init: vkGetPhysicalDeviceMemoryProperties is not free
		 * and FindMemoryType used to call it for every allocation */
		VkPhysicalDeviceMemoryProperties m_memoryProperties{};
		bool m_wideLinesEnabled = false;

		void ProcessPendingDestroys();

		VkRenderPass m_currentRenderPass = VK_NULL_HANDLE;
		Graphics::Framebuffer* m_renderTarget = nullptr;
		Graphics::ShaderProgram* m_activeProgram = nullptr;
		VkDescriptorSet m_activeMaterialSet = VK_NULL_HANDLE;
		VkPipeline m_boundPipeline = VK_NULL_HANDLE;

		bool m_clearColor = false;
		bool m_clearDepth = false;
		bool m_clearStencil = false;
		WpMaths::FVector4 m_clearColorValue = WpMaths::FVector4::Zero;

		uint32_t m_viewportX = 0;
		uint32_t m_viewportY = 0;
		uint32_t m_viewportWidth = 0;
		uint32_t m_viewportHeight = 0;

		std::unordered_map<std::string, VkPipeline> m_pipelines;
		VkPipelineCache m_pipelineCache = VK_NULL_HANDLE;
		std::string m_pipelineCachePath;
		std::unique_ptr<DeviceMemoryPool> m_memoryPool;
		std::unordered_map<uint64_t, VkRenderPass> m_framebufferRenderPasses;

		std::string m_vendor;
		std::string m_hardware;
		std::string m_version;
		std::string m_shadingLanguageVersion;

		Data::PipelineState m_defaultPipelineState;
		Data::PipelineState m_pipelineState;

		static Driver* s_instance;
	};
}
