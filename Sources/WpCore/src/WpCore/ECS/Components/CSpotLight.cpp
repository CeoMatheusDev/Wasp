/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CSpotLight.h>

#include <WpUI/Styling/Style.h>
#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/Drags/DragFloat.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Selection/ColorEdit.h>
#include <WpUI/Widgets/Selection/ComboBox.h>
#include <WpUI/Widgets/Texts/Text.h>

WpCore::ECS::Components::CSpotLight::CSpotLight(ECS::Actor & p_owner) :
	CLight(p_owner)
{
	m_data.type = WpRendering::Settings::ELightType::SPOT;
}

std::string WpCore::ECS::Components::CSpotLight::GetName()
{
	return "Spot Light";
}

std::string WpCore::ECS::Components::CSpotLight::GetTypeName()
{
	return std::string{ComponentTraits<CSpotLight>::Name};
}

float WpCore::ECS::Components::CSpotLight::GetConstant() const
{
	return m_data.constant;
}

float WpCore::ECS::Components::CSpotLight::GetLinear() const
{
	return m_data.linear;
}

float WpCore::ECS::Components::CSpotLight::GetQuadratic() const
{
	return m_data.quadratic;
}

float WpCore::ECS::Components::CSpotLight::GetCutoff() const
{
	return m_data.cutoff;
}

float WpCore::ECS::Components::CSpotLight::GetOuterCutoff() const
{
	return m_data.outerCutoff;
}

void WpCore::ECS::Components::CSpotLight::SetConstant(float p_constant)
{
	m_data.constant = p_constant;
}

void WpCore::ECS::Components::CSpotLight::SetLinear(float p_linear)
{
	m_data.linear = p_linear;
}

void WpCore::ECS::Components::CSpotLight::SetQuadratic(float p_quadratic)
{
	m_data.quadratic = p_quadratic;
}

void WpCore::ECS::Components::CSpotLight::SetCutoff(float p_cutoff)
{
	m_data.cutoff = p_cutoff;
}

void WpCore::ECS::Components::CSpotLight::SetOuterCutoff(float p_outerCutoff)
{
	m_data.outerCutoff = p_outerCutoff;
}

void WpCore::ECS::Components::CSpotLight::SetCastShadows(bool p_enabled)
{
	m_data.castShadows = p_enabled;
}

bool WpCore::ECS::Components::CSpotLight::GetCastShadows() const
{
	return m_data.castShadows;
}

void WpCore::ECS::Components::CSpotLight::SetShadowMapResolution(uint32_t p_resolution)
{
	m_data.shadowMapResolution = p_resolution;
}

uint32_t WpCore::ECS::Components::CSpotLight::GetShadowMapResolution() const
{
	return m_data.shadowMapResolution;
}

void WpCore::ECS::Components::CSpotLight::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	using namespace WpCore::Helpers;

	CLight::OnSerialize(p_doc, p_node);

	Serializer::SerializeFloat(p_doc, p_node, "constant", m_data.constant);
	Serializer::SerializeBoolean(p_doc, p_node, "cast_shadows", m_data.castShadows);
	Serializer::SerializeInt(p_doc, p_node, "shadow_map_resolution", m_data.shadowMapResolution);
	Serializer::SerializeFloat(p_doc, p_node, "linear", m_data.linear);
	Serializer::SerializeFloat(p_doc, p_node, "quadratic", m_data.quadratic);
	Serializer::SerializeFloat(p_doc, p_node, "cutoff", m_data.cutoff);
	Serializer::SerializeFloat(p_doc, p_node, "outercutoff", m_data.outerCutoff);
}

void WpCore::ECS::Components::CSpotLight::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	using namespace WpCore::Helpers;

	CLight::OnDeserialize(p_doc, p_node);

	Serializer::DeserializeFloat(p_doc, p_node, "constant", m_data.constant);

	/* The out-parameter overloads leave the value untouched when the node is missing,
	 * which is what a scene saved before this field existed needs. The returning
	 * overloads start from an uninitialised local, so they must not be used here. */
	Serializer::DeserializeBoolean(p_doc, p_node, "cast_shadows", m_data.castShadows);

	int shadowMapResolution = m_data.shadowMapResolution;
	Serializer::DeserializeInt(p_doc, p_node, "shadow_map_resolution", shadowMapResolution);
	m_data.shadowMapResolution = static_cast<int16_t>(shadowMapResolution);
	Serializer::DeserializeFloat(p_doc, p_node, "linear", m_data.linear);
	Serializer::DeserializeFloat(p_doc, p_node, "quadratic", m_data.quadratic);
	Serializer::DeserializeFloat(p_doc, p_node, "cutoff", m_data.cutoff);
	Serializer::DeserializeFloat(p_doc, p_node, "outercutoff", m_data.outerCutoff);
}

void WpCore::ECS::Components::CSpotLight::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	using namespace WpCore::Helpers;

	CLight::OnInspector(p_root);

	GUIDrawer::DrawScalar<float>(p_root, "Cut-Off", m_data.cutoff, 0.1f, 0.f, 180.f);
	GUIDrawer::DrawScalar<float>(p_root, "Outer Cut-Off", m_data.outerCutoff, 0.1f, 0.f, 180.f);

	GUIDrawer::DrawBoolean(p_root, "Cast Shadows", m_data.castShadows);

	if (m_data.castShadows)
	{
		GUIDrawer::CreateTitle(p_root, "Shadow Map Resolution");

		auto& shadowMapResolution = p_root.CreateWidget<WpUI::Widgets::Selection::ComboBox>(m_data.shadowMapResolution);
		shadowMapResolution.choices = {
			{ 512, "512" },
			{ 1024, "1024" },
			{ 2048, "2048" },
			{ 4096, "4096" },
			{ 8192, "8192" },
			{ 16384, "16384 (Experimental)" }
		};

		auto& shadowMapResolutionDispatcher = shadowMapResolution.AddPlugin<WpUI::Plugins::DataDispatcher<int>>();
		shadowMapResolutionDispatcher.RegisterGatherer([this]() { return m_data.shadowMapResolution; });
		shadowMapResolutionDispatcher.RegisterProvider([this](int p_value) { m_data.shadowMapResolution = static_cast<int16_t>(p_value); });
	}

	GUIDrawer::CreateTitle(p_root, "Fall-off presets");
	auto& presetsRoot = p_root.CreateWidget<WpUI::Widgets::Layout::Group>();

	auto& constantPreset = presetsRoot.CreateWidget<WpUI::Widgets::Buttons::Button>("Constant");
	constantPreset.ClickedEvent += [this] { m_data.constant = 1.f, m_data.linear = m_data.quadratic = 0.f; };
	constantPreset.lineBreak = false;
	constantPreset.backgroundColor = WPUI_STYLE(WarningButton);
	constantPreset.hoveredBackgroundColor = WPUI_STYLE(WarningButtonHovered);
	constantPreset.clickedBackgroundColor = WPUI_STYLE(WarningButtonActive);

	auto& linearPreset = presetsRoot.CreateWidget<WpUI::Widgets::Buttons::Button>("Linear");
	linearPreset.ClickedEvent += [this] { m_data.linear = 1.f, m_data.constant = m_data.quadratic = 0.f; };
	linearPreset.lineBreak = false;
	linearPreset.backgroundColor = WPUI_STYLE(WarningButton);
	linearPreset.hoveredBackgroundColor = WPUI_STYLE(WarningButtonHovered);
	linearPreset.clickedBackgroundColor = WPUI_STYLE(WarningButtonActive);

	auto& quadraticPreset = presetsRoot.CreateWidget<WpUI::Widgets::Buttons::Button>("Quadratic");
	quadraticPreset.ClickedEvent += [this] { m_data.quadratic = 1.f, m_data.constant = m_data.linear = 0.f; };
	quadraticPreset.backgroundColor = WPUI_STYLE(WarningButton);
	quadraticPreset.hoveredBackgroundColor = WPUI_STYLE(WarningButtonHovered);
	quadraticPreset.clickedBackgroundColor = WPUI_STYLE(WarningButtonActive);

	GUIDrawer::DrawScalar<float>(p_root, "Constant", m_data.constant, 0.005f, 0.f);
	GUIDrawer::DrawScalar<float>(p_root, "Linear", m_data.linear, 0.005f, 0.f);
	GUIDrawer::DrawScalar<float>(p_root, "Quadratic", m_data.quadratic, 0.005f, 0.f);
}
