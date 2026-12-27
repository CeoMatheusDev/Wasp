/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CAmbientBoxLight.h>

#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Widgets/Drags/DragFloat.h>
#include <WpUI/Widgets/Selection/ColorEdit.h>

WpCore::ECS::Components::CAmbientBoxLight::CAmbientBoxLight(ECS::Actor & p_owner) :
	CLight(p_owner)
{
	m_data.type = WpRendering::Settings::ELightType::AMBIENT_BOX;

	m_data.intensity = 0.03f;
	m_data.constant = 1.0f;
	m_data.linear = 1.0f;
	m_data.quadratic = 1.0f;
}

std::string WpCore::ECS::Components::CAmbientBoxLight::GetName()
{
	return "Ambient Box Light";
}

std::string WpCore::ECS::Components::CAmbientBoxLight::GetTypeName()
{
	return std::string{ComponentTraits<CAmbientBoxLight>::Name};
}

WpMaths::FVector3 WpCore::ECS::Components::CAmbientBoxLight::GetSize() const
{
	return { m_data.constant, m_data.linear, m_data.quadratic };
}

void WpCore::ECS::Components::CAmbientBoxLight::SetSize(const WpMaths::FVector3& p_size)
{
	m_data.constant = p_size.x;
	m_data.linear = p_size.y;
	m_data.quadratic = p_size.z;
}

void WpCore::ECS::Components::CAmbientBoxLight::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	using namespace WpCore::Helpers;

	CLight::OnSerialize(p_doc, p_node);

	Serializer::SerializeVec3(p_doc, p_node, "size", { m_data.constant, m_data.linear, m_data.quadratic });
}

void WpCore::ECS::Components::CAmbientBoxLight::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	using namespace WpCore::Helpers;

	CLight::OnDeserialize(p_doc, p_node);

	WpMaths::FVector3 size = Serializer::DeserializeVec3(p_doc, p_node, "size");
	m_data.constant = size.x;
	m_data.linear = size.y;
	m_data.quadratic = size.z;
}

void WpCore::ECS::Components::CAmbientBoxLight::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	using namespace WpCore::Helpers;

	CLight::OnInspector(p_root);

	auto sizeGatherer = [this]() -> WpMaths::FVector3 { return { m_data.constant, m_data.linear, m_data.quadratic }; };
	auto sizeProvider = [this](const WpMaths::FVector3& p_data) { m_data.constant = p_data.x; m_data.linear = p_data.y, m_data.quadratic = p_data.z; };

	GUIDrawer::DrawVec3(p_root, "Size", sizeGatherer, sizeProvider, 0.1f, 0.f);
}
