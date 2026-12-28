/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CDirectionalLight.h>

#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Widgets/Drags/DragFloat.h>
#include <WpUI/Widgets/Selection/ColorEdit.h>
#include <WpUI/Widgets/Selection/ComboBox.h>

WpCore::ECS::Components::CDirectionalLight::CDirectionalLight(ECS::Actor & p_owner) :
	CLight(p_owner)
{
	m_data.type = WpRendering::Settings::ELightType::DIRECTIONAL;
	m_data.castShadows = true;
}

std::string WpCore::ECS::Components::CDirectionalLight::GetName()
{
	return "Directional Light";
}

std::string WpCore::ECS::Components::CDirectionalLight::GetTypeName()
{
	return std::string{ComponentTraits<CDirectionalLight>::Name};
}

void WpCore::ECS::Components::CDirectionalLight::SetCastShadows(bool p_enabled)
{
	m_data.castShadows = p_enabled;
}

bool WpCore::ECS::Components::CDirectionalLight::GetCastShadows() const
{
	return m_data.castShadows;
}

void WpCore::ECS::Components::CDirectionalLight::SetShadowAreaSize(float p_shadowAreaSize)
{
	m_data.shadowAreaSize = p_shadowAreaSize;
}

float WpCore::ECS::Components::CDirectionalLight::GetShadowAreaSize() const
{
	return m_data.shadowAreaSize;
}

void WpCore::ECS::Components::CDirectionalLight::SetShadowFollowCamera(bool p_enabled)
{
	m_data.shadowFollowCamera = p_enabled;
}

bool WpCore::ECS::Components::CDirectionalLight::GetShadowFollowCamera() const
{
	return m_data.shadowFollowCamera;
}

void WpCore::ECS::Components::CDirectionalLight::SetShadowMapResolution(uint32_t p_resolution)
{
	m_data.shadowMapResolution = p_resolution;
}

uint32_t WpCore::ECS::Components::CDirectionalLight::GetShadowMapResolution() const
{
	return m_data.shadowMapResolution;
}

void WpCore::ECS::Components::CDirectionalLight::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	CLight::OnSerialize(p_doc, p_node);
	WpCore::Helpers::Serializer::SerializeBoolean(p_doc, p_node, "cast_shadows", m_data.castShadows);
	WpCore::Helpers::Serializer::SerializeFloat(p_doc, p_node, "shadow_area_size", m_data.shadowAreaSize);
	WpCore::Helpers::Serializer::SerializeBoolean(p_doc, p_node, "shadow_follow_camera", m_data.shadowFollowCamera);
	WpCore::Helpers::Serializer::SerializeInt(p_doc, p_node, "shadow_map_resolution", m_data.shadowMapResolution);
}

void WpCore::ECS::Components::CDirectionalLight::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	CLight::OnDeserialize(p_doc, p_node);
	/* Out-parameter overloads: the value is only written when the node exists, so a
	 * scene saved before a field was added keeps the default instead of reading an
	 * uninitialised local from the returning overload (which is UB) */
	WpCore::Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "cast_shadows", m_data.castShadows);
	WpCore::Helpers::Serializer::DeserializeFloat(p_doc, p_node, "shadow_area_size", m_data.shadowAreaSize);
	WpCore::Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "shadow_follow_camera", m_data.shadowFollowCamera);

	int shadowMapResolution = m_data.shadowMapResolution;
	WpCore::Helpers::Serializer::DeserializeInt(p_doc, p_node, "shadow_map_resolution", shadowMapResolution);
	m_data.shadowMapResolution = static_cast<int16_t>(shadowMapResolution);
}

void WpCore::ECS::Components::CDirectionalLight::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	CLight::OnInspector(p_root);
	WpCore::Helpers::GUIDrawer::DrawBoolean(p_root, "Cast Shadows", m_data.castShadows);
	WpCore::Helpers::GUIDrawer::DrawScalar(p_root, "Shadow Area Size", m_data.shadowAreaSize);
	WpCore::Helpers::GUIDrawer::DrawBoolean(p_root, "Shadow Follow Camera", m_data.shadowFollowCamera);
	
	Helpers::GUIDrawer::CreateTitle(p_root, "Shadow Map Resolution");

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
	shadowMapResolutionDispatcher.RegisterProvider([this](int p_choice) { m_data.shadowMapResolution = p_choice; });
}
