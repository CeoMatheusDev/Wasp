/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpCore/Rendering/PostProcess/AEffect.h"

WpCore::Rendering::PostProcess::AEffect::AEffect(WpRendering::Core::CompositeRenderer& p_renderer) :
	m_renderer(p_renderer)
{
}

bool WpCore::Rendering::PostProcess::AEffect::IsApplicable(const EffectSettings& p_settings) const
{
	return p_settings.enabled;
}
