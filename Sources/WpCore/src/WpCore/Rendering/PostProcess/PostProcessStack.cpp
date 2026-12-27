/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpCore/Rendering/PostProcess/PostProcessStack.h"
#include "WpCore/Rendering/PostProcess/BloomEffect.h"
#include "WpCore/Rendering/PostProcess/FXAAEffect.h"
#include "WpCore/Rendering/PostProcess/TonemappingEffect.h"
#include "WpCore/Rendering/PostProcess/AutoExposureEffect.h"

WpCore::Rendering::PostProcess::PostProcessStack::PostProcessStack()
{
	Set<BloomEffect>(BloomSettings());
	Set<AutoExposureEffect>(AutoExposureSettings());
	Set<FXAAEffect>(FXAASettings());
	Set<TonemappingEffect>(TonemappingSettings());
}

WpCore::Rendering::PostProcess::EffectSettings& WpCore::Rendering::PostProcess::PostProcessStack::Get(const std::type_index& type)
{
	auto it = m_settings.find(type);
	WPASSERT(it != m_settings.end(), "Settings not found for the given Effect type");
	return *it->second;
}

const WpCore::Rendering::PostProcess::EffectSettings& WpCore::Rendering::PostProcess::PostProcessStack::Get(const std::type_index& type) const
{
	auto it = m_settings.find(type);
	WPASSERT(it != m_settings.end(), "Settings not found for the given Effect type");
	return *it->second;
}