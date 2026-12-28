/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Components/CPostProcessStack.h>
#include <WpUI/Widgets/Visual/Separator.h>
#include <WpUI/Widgets/Layout/Spacing.h>
#include <WpUI/Widgets/Selection/ComboBox.h>

WpCore::ECS::Components::CPostProcessStack::CPostProcessStack(ECS::Actor& p_owner) : AComponent(p_owner)
{
}

std::string WpCore::ECS::Components::CPostProcessStack::GetName()
{
	return "Post Process Stack";
}

std::string WpCore::ECS::Components::CPostProcessStack::GetTypeName()
{
	return std::string{ComponentTraits<CPostProcessStack>::Name};
}

void WpCore::ECS::Components::CPostProcessStack::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	auto& bloomSettings = m_settings.Get<Rendering::PostProcess::BloomEffect, Rendering::PostProcess::BloomSettings>();
	auto& autoExposureSettings = m_settings.Get<Rendering::PostProcess::AutoExposureEffect, Rendering::PostProcess::AutoExposureSettings>();
	auto& fxaaSettings = m_settings.Get<Rendering::PostProcess::FXAAEffect, Rendering::PostProcess::FXAASettings>();
	auto& tonemappingSettings = m_settings.Get<Rendering::PostProcess::TonemappingEffect, Rendering::PostProcess::TonemappingSettings>();

	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "bloom_enabled", bloomSettings.enabled);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "bloom_intensity", bloomSettings.intensity);
	Helpers::Serializer::SerializeInt(p_doc, p_node, "bloom_passes", bloomSettings.passes);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "bloom_threshold", bloomSettings.threshold);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "bloom_soft_knee", bloomSettings.softKnee);

	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "auto_exposure_enabled", autoExposureSettings.enabled);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "auto_exposure_center_weight_bias", autoExposureSettings.centerWeightBias);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "auto_exposure_luminance_min", autoExposureSettings.minLuminanceEV);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "auto_exposure_luminance_max", autoExposureSettings.maxLuminanceEV);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "auto_exposure_exposure_compensation", autoExposureSettings.exposureCompensationEV);
	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "auto_exposure_progressive", autoExposureSettings.progressive);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "auto_exposure_speed_up", autoExposureSettings.speedUp);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "auto_exposure_speed_down", autoExposureSettings.speedDown);

	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "tonemapping_enabled", tonemappingSettings.enabled);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "tonemapping_exposure", tonemappingSettings.exposure);
	Helpers::Serializer::SerializeInt(p_doc, p_node, "tonemapping_mode", static_cast<int>(tonemappingSettings.mode));
	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "tonemapping_gamma_correction", tonemappingSettings.gammaCorrection);

	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "fxaa_enabled", fxaaSettings.enabled);
}

void WpCore::ECS::Components::CPostProcessStack::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	auto& bloomSettings = m_settings.Get<Rendering::PostProcess::BloomEffect, Rendering::PostProcess::BloomSettings>();
	auto& autoExposureSettings = m_settings.Get<Rendering::PostProcess::AutoExposureEffect, Rendering::PostProcess::AutoExposureSettings>();
	auto& fxaaSettings = m_settings.Get<Rendering::PostProcess::FXAAEffect, Rendering::PostProcess::FXAASettings>();
	auto& tonemappingSettings = m_settings.Get<Rendering::PostProcess::TonemappingEffect, Rendering::PostProcess::TonemappingSettings>();

	Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "bloom_enabled", bloomSettings.enabled);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "bloom_intensity", bloomSettings.intensity);
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "bloom_passes", bloomSettings.passes);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "bloom_threshold", bloomSettings.threshold);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "bloom_soft_knee", bloomSettings.softKnee);

	Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "auto_exposure_enabled", autoExposureSettings.enabled);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "auto_exposure_center_weight_bias", autoExposureSettings.centerWeightBias);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "auto_exposure_min_luminance", autoExposureSettings.minLuminanceEV);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "auto_exposure_max_luminance", autoExposureSettings.maxLuminanceEV);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "auto_exposure_exposure_compensation", autoExposureSettings.exposureCompensationEV);
	Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "auto_exposure_progressive", autoExposureSettings.progressive);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "auto_exposure_speed_up", autoExposureSettings.speedUp);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "auto_exposure_speed_down", autoExposureSettings.speedDown);

	Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "tonemapping_enabled", tonemappingSettings.enabled);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "tonemapping_exposure", tonemappingSettings.exposure);
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "tonemapping_mode", reinterpret_cast<int&>(tonemappingSettings.mode));
	Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "tonemapping_gamma_correction", tonemappingSettings.gammaCorrection);

	Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "fxaa_enabled", fxaaSettings.enabled);
}

void WpCore::ECS::Components::CPostProcessStack::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	auto& bloomSettings = m_settings.Get<Rendering::PostProcess::BloomEffect, Rendering::PostProcess::BloomSettings>();
	auto& autoExposureSettings = m_settings.Get<Rendering::PostProcess::AutoExposureEffect, Rendering::PostProcess::AutoExposureSettings>();
	auto& fxaaSettings = m_settings.Get<Rendering::PostProcess::FXAAEffect, Rendering::PostProcess::FXAASettings>();
	auto& tonemappingSettings = m_settings.Get<Rendering::PostProcess::TonemappingEffect, Rendering::PostProcess::TonemappingSettings>();

	WpCore::Helpers::GUIDrawer::DrawBoolean(p_root, "Auto Exposure Enabled", autoExposureSettings.enabled);
	WpCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Auto Exposure Center Weight Bias", autoExposureSettings.centerWeightBias, 0.1f, 0.0f, 1.0f);
	WpCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Auto Exposure Min Luminance (EV)", autoExposureSettings.minLuminanceEV, 0.1f, WpCore::Helpers::GUIDrawer::_MIN_FLOAT, WpCore::Helpers::GUIDrawer::_MAX_FLOAT);
	WpCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Auto Exposure Max Luminance (EV)", autoExposureSettings.maxLuminanceEV, 0.1f, WpCore::Helpers::GUIDrawer::_MIN_FLOAT, WpCore::Helpers::GUIDrawer::_MAX_FLOAT);
	WpCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Auto Exposure Exposure Compensation (EV)", autoExposureSettings.exposureCompensationEV, 0.1f, WpCore::Helpers::GUIDrawer::_MIN_FLOAT, WpCore::Helpers::GUIDrawer::_MAX_FLOAT);
	WpCore::Helpers::GUIDrawer::DrawBoolean(p_root, "Auto Exposure Progressive", autoExposureSettings.progressive);
	WpCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Auto Exposure Speed Up", autoExposureSettings.speedUp);
	WpCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Auto Exposure Speed Down", autoExposureSettings.speedDown);

	p_root.CreateWidget<WpUI::Widgets::Visual::Separator>();

	WpCore::Helpers::GUIDrawer::DrawBoolean(p_root, "Bloom Enabled", bloomSettings.enabled);
	WpCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Bloom Intensity", bloomSettings.intensity, 0.1f, 0.0f, Rendering::PostProcess::BloomConstants::kMaxBloomIntensity);
	WpCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Bloom Threshold", bloomSettings.threshold, 0.01f, Rendering::PostProcess::BloomConstants::kMinBloomThreshold, Rendering::PostProcess::BloomConstants::kMaxBloomThreshold);
	WpCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Bloom Soft Knee", bloomSettings.softKnee, 0.01f, 0.0f, 1.0f);
	WpCore::Helpers::GUIDrawer::DrawScalar<int>(p_root, "Bloom Passes", bloomSettings.passes, 1, Rendering::PostProcess::BloomConstants::kMinPassCount, Rendering::PostProcess::BloomConstants::kMaxPassCount);

	p_root.CreateWidget<WpUI::Widgets::Visual::Separator>();

	WpCore::Helpers::GUIDrawer::DrawBoolean(p_root, "Tonemapping Enabled", tonemappingSettings.enabled);
	WpCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Tonemapping Exposure", tonemappingSettings.exposure, 0.05f, 0.0f);
	Helpers::GUIDrawer::CreateTitle(p_root, "Tonemapping Mode");
	auto& tonemappingMode = p_root.CreateWidget<WpUI::Widgets::Selection::ComboBox>(static_cast<int>(tonemappingSettings.mode));
	tonemappingMode.choices = {
		{ 0, "Neutral" },
		{ 1, "Reinhard" },
		{ 2, "Reinhard-Jodie" },
		{ 3, "Uncharted 2" },
		{ 4, "Uncharted 2 (Filmic)" },
		{ 5, "ACES" }
	};
	tonemappingMode.ValueChangedEvent += [this](int p_choice) {
		auto& tonemappingSettings = m_settings.Get<Rendering::PostProcess::TonemappingEffect, Rendering::PostProcess::TonemappingSettings>();
		tonemappingSettings.mode = static_cast<WpCore::Rendering::PostProcess::ETonemappingMode>(p_choice);
	};
	/* The gamma correction of the tone mapping pass is no longer a choice: the
	 * render targets are linear and the swapchain is UNORM, so that pass is
	 * the single place where the frame becomes display values. The field is
	 * still serialized to keep old scene files loadable. */
	static_cast<void>(tonemappingSettings);

	p_root.CreateWidget<WpUI::Widgets::Visual::Separator>();

	WpCore::Helpers::GUIDrawer::DrawBoolean(p_root, "FXAA Enabled", fxaaSettings.enabled);
}

const WpCore::Rendering::PostProcess::PostProcessStack& WpCore::ECS::Components::CPostProcessStack::GetStack()
{
	return m_settings;
}

const WpCore::Rendering::PostProcess::BloomSettings& WpCore::ECS::Components::CPostProcessStack::GetBloomSettings() const
{
	return m_settings.Get<Rendering::PostProcess::BloomEffect, Rendering::PostProcess::BloomSettings>();
}

const WpCore::Rendering::PostProcess::AutoExposureSettings& WpCore::ECS::Components::CPostProcessStack::GetAutoExposureSettings() const
{
	return m_settings.Get<Rendering::PostProcess::AutoExposureEffect, Rendering::PostProcess::AutoExposureSettings>();
}

const WpCore::Rendering::PostProcess::TonemappingSettings& WpCore::ECS::Components::CPostProcessStack::GetTonemappingSettings() const
{
	return m_settings.Get<Rendering::PostProcess::TonemappingEffect, Rendering::PostProcess::TonemappingSettings>();
}

const WpCore::Rendering::PostProcess::FXAASettings& WpCore::ECS::Components::CPostProcessStack::GetFXAASettings() const
{
	return m_settings.Get<Rendering::PostProcess::FXAAEffect, Rendering::PostProcess::FXAASettings>();
}

void WpCore::ECS::Components::CPostProcessStack::SetBloomSettings(const WpCore::Rendering::PostProcess::BloomSettings& p_settings)
{
	m_settings.Set<Rendering::PostProcess::BloomEffect>(p_settings);
}

void WpCore::ECS::Components::CPostProcessStack::SetAutoExposureSettings(const WpCore::Rendering::PostProcess::AutoExposureSettings& p_settings)
{
	m_settings.Set<Rendering::PostProcess::AutoExposureSettings>(p_settings);
}

void WpCore::ECS::Components::CPostProcessStack::SetTonemappingSettings(const WpCore::Rendering::PostProcess::TonemappingSettings& p_settings)
{
	m_settings.Set<Rendering::PostProcess::TonemappingEffect>(p_settings);
}

void WpCore::ECS::Components::CPostProcessStack::SetFXAASettings(const WpCore::Rendering::PostProcess::FXAASettings& p_settings)
{
	m_settings.Set<Rendering::PostProcess::FXAAEffect>(p_settings);
}
