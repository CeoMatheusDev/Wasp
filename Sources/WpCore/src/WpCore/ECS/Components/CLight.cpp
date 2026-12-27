/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CLight.h>

#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Widgets/Drags/DragFloat.h>
#include <WpUI/Widgets/Selection/ColorEdit.h>
#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/Layout/Group.h>

WpCore::ECS::Components::CLight::CLight(ECS::Actor & p_owner) :
	AComponent(p_owner),
	m_data{ p_owner.transform.GetFTransform() }
{
}

WpRendering::Entities::Light& WpCore::ECS::Components::CLight::GetData()
{
	return m_data;
}

const WpMaths::FVector3& WpCore::ECS::Components::CLight::GetColor() const
{
	return m_data.color;
}

float WpCore::ECS::Components::CLight::GetIntensity() const
{
	return m_data.intensity;
}

void WpCore::ECS::Components::CLight::SetColor(const WpMaths::FVector3& p_color)
{
	m_data.color = p_color;
}

void WpCore::ECS::Components::CLight::SetIntensity(float p_intensity)
{
	m_data.intensity = p_intensity;
}

void WpCore::ECS::Components::CLight::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	using namespace WpCore::Helpers;

	Serializer::SerializeVec3(p_doc, p_node, "color", m_data.color);
	Serializer::SerializeFloat(p_doc, p_node, "intensity", m_data.intensity);
}

void WpCore::ECS::Components::CLight::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	using namespace WpCore::Helpers;

	Serializer::DeserializeVec3(p_doc, p_node, "color", m_data.color);
	Serializer::DeserializeFloat(p_doc, p_node, "intensity", m_data.intensity);
}

void WpCore::ECS::Components::CLight::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	using namespace WpCore::Helpers;

	GUIDrawer::DrawColor(p_root, "Color", reinterpret_cast<WpUI::Types::Color&>(m_data.color));
	GUIDrawer::DrawScalar<float>(p_root, "Intensity", m_data.intensity, 0.005f, GUIDrawer::_MIN_FLOAT, GUIDrawer::_MAX_FLOAT);
}
