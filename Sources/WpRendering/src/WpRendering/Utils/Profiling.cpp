/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpRendering/Context/Driver.h>
#include <WpRendering/Utils/Profiling.h>

namespace
{
	/* The render thread is the only one recording GPU work, so a plain static
	 * is enough (the same assumption the driver makes for its own state) */
	TracyVkCtx s_tracyVkContext = nullptr;
}

void WpRendering::Utils::SetTracyVkContext(TracyVkCtx p_context)
{
	s_tracyVkContext = p_context;
}

TracyVkCtx WpRendering::Utils::GetTracyVkContext()
{
	return s_tracyVkContext;
}

VkCommandBuffer WpRendering::Utils::GetGpuProfilingCommandBuffer()
{
	auto* driver = WpRendering::Context::Driver::GetInstance();

	return driver != nullptr ? driver->GetRecordingCommandBuffer() : VK_NULL_HANDLE;
}

bool WpRendering::Utils::IsGpuProfilingAvailable()
{
	/* Both conditions matter: without a context there is nowhere to report the
	 * timestamps to, and without a recording command buffer there is nowhere to
	 * write them */
	return s_tracyVkContext != nullptr && GetGpuProfilingCommandBuffer() != VK_NULL_HANDLE;
}

void WpRendering::Utils::CollectGpuProfiling(VkCommandBuffer p_commandBuffer)
{
#if defined(TRACY_ENABLE)
	if (s_tracyVkContext == nullptr || p_commandBuffer == VK_NULL_HANDLE)
		return;

	/* Also records the vkCmdResetQueryPool of the collected range into this
	 * command buffer, which is why it has to still be recording */
	TracyVkCollect(s_tracyVkContext, p_commandBuffer);
#else
	(void)p_commandBuffer;
#endif
}
