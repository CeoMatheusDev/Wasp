/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/


#include <WpRendering/Core/ARenderPass.h>
#include <WpRendering/Core/CompositeRenderer.h>
#include <WpRendering/Data/PipelineState.h>

#include <WpDebug/Assertion.h>

WpRendering::Core::ARenderPass::ARenderPass(Core::CompositeRenderer& p_renderer)
	: m_renderer(p_renderer)
{
}

void WpRendering::Core::ARenderPass::SetEnabled(bool p_enabled)
{
	WPASSERT(!m_renderer.IsDrawing(), "Cannot toggle a render feature while rendering is in progress.");
	m_enabled = p_enabled;
}

bool WpRendering::Core::ARenderPass::IsEnabled() const
{
	return m_enabled;
}

void WpRendering::Core::ARenderPass::OnBeginFrame(const Data::FrameDescriptor& p_frameDescriptor)
{
}

void WpRendering::Core::ARenderPass::OnEndFrame()
{
}
