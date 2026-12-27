/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpRendering/Features/ARenderFeature.h"
#include "WpRendering/Core/ABaseRenderer.h"
#include "WpRendering/Core/CompositeRenderer.h"

WpRendering::Features::ARenderFeature::ARenderFeature(
	Core::CompositeRenderer& p_renderer,
	EFeatureExecutionPolicy p_executionPolicy
) :
	m_renderer(p_renderer),
	m_executionPolicy(p_executionPolicy)
{
}

bool WpRendering::Features::ARenderFeature::IsEnabled() const
{
	return m_executionPolicy != EFeatureExecutionPolicy::NEVER;
}

bool WpRendering::Features::ARenderFeature::IsEnabledFor(std::type_index p_type) const
{
	return (m_executionPolicy == EFeatureExecutionPolicy::ALWAYS) ||
		(m_executionPolicy == EFeatureExecutionPolicy::WHITELIST_ONLY && m_whitelist.contains(p_type)) ||
		(m_executionPolicy == EFeatureExecutionPolicy::DEFAULT && !m_blacklist.contains(p_type));
}

WpRendering::Features::ARenderFeature& WpRendering::Features::ARenderFeature::Except(std::type_index p_type)
{
	WPASSERT(!m_renderer.IsDrawing(), "Cannot add a render pass to the blacklist while rendering is in progress.");
	m_blacklist.insert(p_type);
	return *this;
}

WpRendering::Features::ARenderFeature& WpRendering::Features::ARenderFeature::Include(std::type_index p_type)
{
	WPASSERT(!m_renderer.IsDrawing(), "Cannot add a render pass to the whitelist while rendering is in progress.");
	m_whitelist.insert(p_type);
	return *this;
}

void WpRendering::Features::ARenderFeature::SetExecutionPolicy(EFeatureExecutionPolicy p_policy)
{
	WPASSERT(!m_renderer.IsDrawing(), "Cannot set the execution policy while rendering is in progress.");
	m_executionPolicy = p_policy;
}

WpRendering::Features::EFeatureExecutionPolicy WpRendering::Features::ARenderFeature::GetExecutionPolicy() const
{
	return m_executionPolicy;
}

void WpRendering::Features::ARenderFeature::OnBeginFrame(const Data::FrameDescriptor& p_frameDescriptor)
{
}

void WpRendering::Features::ARenderFeature::OnEndFrame()
{
}

void WpRendering::Features::ARenderFeature::OnBeforeDraw(Data::PipelineState& p_pso, const Entities::Drawable& p_drawable)
{
}

void WpRendering::Features::ARenderFeature::OnAfterDraw(const Entities::Drawable& p_drawable)
{
}
