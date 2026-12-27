/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CPointLight.h>

#include <WpUI/Styling/Style.h>
#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Widgets/Drags/DragFloat.h>
#include <WpUI/Widgets/Selection/ColorEdit.h>
#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/Layout/Group.h>

WpCore::ECS::Components::CPointLight::CPointLight(ECS::Actor& p_owner) :
	CLight(p_owner)
{
	m_data.type = WpRendering::Settings::ELightType::POINT;
}

std::string WpCore::ECS::Components::CPointLight::GetName()
{
	return "Point Light";
}

std::string WpCore::ECS::Components::CPointLight::GetTypeName()
{
	return std::string{ComponentTraits<CPointLight>::Name};
}

float WpCore::ECS::Components::CPointLight::GetConstant() const
{
	return m_data.constant;
}

float WpCore::ECS::Components::CPointLight::GetLinear() const
{
	return m_data.linear;
}

float WpCore::ECS::Components::CPointLight::GetQuadratic() const
{
	return m_data.quadratic;
}

void WpCore::ECS::Components::CPointLight::SetConstant(float p_constant)
{
	m_data.constant = p_constant;
}

void WpCore::ECS::Components::CPointLight::SetLinear(float p_linear)
{
	m_data.linear = p_linear;
}

void WpCore::ECS::Components::CPointLight::SetQuadratic(float p_quadratic)
{
	m_data.quadratic = p_quadratic;
}

void WpCore::ECS::Components::CPointLight::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	using namespace WpCore::Helpers;

	CLight::OnSerialize(p_doc, p_node);

	Serializer::SerializeFloat(p_doc, p_node, "constant", m_data.constant);
	Serializer::SerializeFloat(p_doc, p_node, "linear", m_data.linear);
	Serializer::SerializeFloat(p_doc, p_node, "quadratic", m_data.quadratic);
}

void WpCore::ECS::Components::CPointLight::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	using namespace WpCore::Helpers;

	CLight::OnDeserialize(p_doc, p_node);

	Serializer::DeserializeFloat(p_doc, p_node, "constant", m_data.constant);
	Serializer::DeserializeFloat(p_doc, p_node, "linear", m_data.linear);
	Serializer::DeserializeFloat(p_doc, p_node, "quadratic", m_data.quadratic);
}

void WpCore::ECS::Components::CPointLight::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	using namespace WpCore::Helpers;

	CLight::OnInspector(p_root);

	GUIDrawer::CreateTitle(p_root, "Fall-off presets");
	auto& presetsRoot = p_root.CreateWidget<WpUI::Widgets::Layout::Group>();

	auto& constantPreset = presetsRoot.CreateWidget<WpUI::Widgets::Buttons::Button>("Constant");
	constantPreset.ClickedEvent += [this] { m_data.constant = 1.f, m_data.linear = m_data.quadratic = 0.f; };
	constantPreset.lineBreak = false;
	constantPreset.backgroundColor       = WPUI_STYLE(WarningButton);
	constantPreset.hoveredBackgroundColor = WPUI_STYLE(WarningButtonHovered);
	constantPreset.clickedBackgroundColor = WPUI_STYLE(WarningButtonActive);

	auto& linearPreset = presetsRoot.CreateWidget<WpUI::Widgets::Buttons::Button>("Linear");
	linearPreset.ClickedEvent += [this] { m_data.linear = 1.f, m_data.constant = m_data.quadratic = 0.f; };
	linearPreset.lineBreak = false;
	linearPreset.backgroundColor       = WPUI_STYLE(WarningButton);
	linearPreset.hoveredBackgroundColor = WPUI_STYLE(WarningButtonHovered);
	linearPreset.clickedBackgroundColor = WPUI_STYLE(WarningButtonActive);

	auto& quadraticPreset = presetsRoot.CreateWidget<WpUI::Widgets::Buttons::Button>("Quadratic");
	quadraticPreset.ClickedEvent += [this] { m_data.quadratic = 1.f, m_data.constant = m_data.linear = 0.f; };
	quadraticPreset.backgroundColor       = WPUI_STYLE(WarningButton);
	quadraticPreset.hoveredBackgroundColor = WPUI_STYLE(WarningButtonHovered);
	quadraticPreset.clickedBackgroundColor = WPUI_STYLE(WarningButtonActive);

	GUIDrawer::DrawScalar<float>(p_root, "Constant", m_data.constant, 0.005f, 0.f);
	GUIDrawer::DrawScalar<float>(p_root, "Linear", m_data.linear, 0.005f, 0.f);
	GUIDrawer::DrawScalar<float>(p_root, "Quadratic", m_data.quadratic, 0.005f, 0.f);
}
