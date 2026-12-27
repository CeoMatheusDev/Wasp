/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/ECS/Components/CSkinnedMeshRenderer.h>

#include <WpUI/Plugins/DDTarget.h>
#include <WpUI/Styling/Style.h>
#include <WpUI/Widgets/Drags/DragFloat.h>
#include <WpUI/Widgets/Selection/CheckBox.h>
#include <WpUI/Widgets/Selection/ComboBox.h>
#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Widgets/Texts/TextColored.h>
#include <WpUI/Widgets/Visual/Image.h>

WpCore::ECS::Components::CModelRenderer::CModelRenderer(ECS::Actor& p_owner) : AComponent(p_owner)
{
	m_modelChangedEvent += [this]()
	{
		if (auto skinnedMeshRenderer = owner.GetComponent<CSkinnedMeshRenderer>())
			skinnedMeshRenderer->NotifyModelChanged();
	};
}

std::string WpCore::ECS::Components::CModelRenderer::GetName()
{
	return "Model Renderer";
}

std::string WpCore::ECS::Components::CModelRenderer::GetTypeName()
{
	return std::string{ComponentTraits<CModelRenderer>::Name};
}

void WpCore::ECS::Components::CModelRenderer::SetModel(WpRendering::Resources::Model* p_model)
{
	m_model = p_model;
	m_modelChangedEvent.Invoke();
}

WpRendering::Resources::Model * WpCore::ECS::Components::CModelRenderer::GetModel() const
{
	return m_model;
}

void WpCore::ECS::Components::CModelRenderer::SetFrustumBehaviour(EFrustumBehaviour p_boundingMode)
{
	m_frustumBehaviour = p_boundingMode;
}

WpCore::ECS::Components::CModelRenderer::EFrustumBehaviour WpCore::ECS::Components::CModelRenderer::GetFrustumBehaviour() const
{
	return m_frustumBehaviour;
}

const WpRendering::Geometry::BoundingSphere& WpCore::ECS::Components::CModelRenderer::GetCustomBoundingSphere() const
{
	return m_customBoundingSphere;
}

void WpCore::ECS::Components::CModelRenderer::SetCustomBoundingSphere(const WpRendering::Geometry::BoundingSphere& p_boundingSphere)
{
	m_customBoundingSphere = p_boundingSphere;
}

void WpCore::ECS::Components::CModelRenderer::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	WpCore::Helpers::Serializer::SerializeModel(p_doc, p_node, "model", m_model);
	WpCore::Helpers::Serializer::SerializeInt(p_doc, p_node, "frustum_behaviour", reinterpret_cast<int&>(m_frustumBehaviour));
	WpCore::Helpers::Serializer::SerializeVec3(p_doc, p_node, "custom_bounding_sphere_position", m_customBoundingSphere.position);
	WpCore::Helpers::Serializer::SerializeFloat(p_doc, p_node, "custom_bounding_sphere_radius", m_customBoundingSphere.radius);
}

void WpCore::ECS::Components::CModelRenderer::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode* p_node)
{
	WpRendering::Resources::Model* model = nullptr;
	WpCore::Helpers::Serializer::DeserializeModel(p_doc, p_node, "model", model);
	SetModel(model);

	WpCore::Helpers::Serializer::DeserializeInt(p_doc, p_node, "frustum_behaviour", reinterpret_cast<int&>(m_frustumBehaviour));
	WpCore::Helpers::Serializer::DeserializeVec3(p_doc, p_node, "custom_bounding_sphere_position", m_customBoundingSphere.position);
	WpCore::Helpers::Serializer::DeserializeFloat(p_doc, p_node, "custom_bounding_sphere_radius", m_customBoundingSphere.radius);
}

void WpCore::ECS::Components::CModelRenderer::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	using namespace WpCore::Helpers;

	GUIDrawer::DrawMesh(p_root, "Model", m_model, &m_modelChangedEvent);

	GUIDrawer::CreateTitle(p_root, "Frustum Culling Behaviour");
	auto& boundingMode = p_root.CreateWidget<WpUI::Widgets::Selection::ComboBox>(0);
	boundingMode.choices.emplace(0, "Disabled");
	// [[deprecated]] boundingMode.choices.emplace(1, "Model Bounds");
	boundingMode.choices.emplace(2, "Mesh Bounds");
	boundingMode.choices.emplace(3, "Custom Bounds");
	auto& boundingModeDispatcher = boundingMode.AddPlugin<WpUI::Plugins::DataDispatcher<int>>();
	boundingModeDispatcher.RegisterReference(reinterpret_cast<int&>(m_frustumBehaviour));

	auto& centerLabel = p_root.CreateWidget<WpUI::Widgets::Texts::TextColored>("Bounding Sphere Center", WPUI_STYLE(InspectorTitle));
	auto& centerWidget = p_root.CreateWidget<WpUI::Widgets::Drags::DragMultipleScalars<float, 3>>(GUIDrawer::GetDataType<float>(), GUIDrawer::_MIN_FLOAT, GUIDrawer::_MAX_FLOAT, 0.f, 0.05f, "", GUIDrawer::GetFormat<float>());
	auto& centerDispatcher = centerWidget.AddPlugin<WpUI::Plugins::DataDispatcher<std::array<float, 3>>>();
	centerDispatcher.RegisterReference(reinterpret_cast<std::array<float, 3>&>(m_customBoundingSphere.position));

	auto& radiusLabel = p_root.CreateWidget<WpUI::Widgets::Texts::TextColored>("Bounding Sphere Radius", WPUI_STYLE(InspectorTitle));
	auto& radiusWidget = p_root.CreateWidget<WpUI::Widgets::Drags::DragFloat>(0.0f, GUIDrawer::_MAX_FLOAT, 0.f, 0.1f);
	auto& radiusDispatcher = radiusWidget.AddPlugin<WpUI::Plugins::DataDispatcher<float>>();
	radiusDispatcher.RegisterReference(m_customBoundingSphere.radius);

	boundingMode.ValueChangedEvent += [&](int p_choice)
	{
		centerLabel.enabled = centerWidget.enabled = radiusLabel.enabled = radiusWidget.enabled = p_choice == 3;
	};

	centerLabel.enabled = centerWidget.enabled = radiusLabel.enabled = radiusWidget.enabled = m_frustumBehaviour == EFrustumBehaviour::CUSTOM_BOUNDS;
}
