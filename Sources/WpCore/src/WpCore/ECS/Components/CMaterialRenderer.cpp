/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <format>
#include <tinyxml2.h>

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Helpers/GUIDrawer.h>
#include <WpCore/ResourceManagement/MaterialManager.h>
#include <WpRendering/Resources/Parsers/EmbeddedAssetPath.h>

#include <WpUI/Widgets/InputFields/AssetField.h>
#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Widgets/Visual/Separator.h>

#include <imgui.h>

namespace
{
	// FIXME: Very dirty, but hey, it works!
	// This widget essentially allow us to inject some code (callback)
	// in the middle of the UI drawing. In this case, it is used to keep
	// the material list up-to-date with the model.
	class ModelWatcher final : public WpUI::Widgets::AWidget
	{
	public:
		std::function<void()> callback;

	protected:
		void _Draw_Impl() override
		{
			callback();
		}
	};
}

WpCore::ECS::Components::CMaterialRenderer::CMaterialRenderer(ECS::Actor & p_owner) : AComponent(p_owner)
{
	m_materials.fill(nullptr);

	for (auto& field : m_materialFields)
		field.fill(nullptr);
}

std::string WpCore::ECS::Components::CMaterialRenderer::GetName()
{
	return "Material Renderer";
}

std::string WpCore::ECS::Components::CMaterialRenderer::GetTypeName()
{
	return std::string{ComponentTraits<CMaterialRenderer>::Name};
}

void WpCore::ECS::Components::CMaterialRenderer::FillWithMaterial(WpCore::Resources::Material & p_material)
{
	for (uint8_t i = 0; i < m_materials.size(); ++i)
		m_materials[i] = &p_material;
}

void WpCore::ECS::Components::CMaterialRenderer::SetMaterialAtIndex(uint8_t p_index, WpCore::Resources::Material& p_material)
{
	m_materials[p_index] = &p_material;
}

WpCore::Resources::Material* WpCore::ECS::Components::CMaterialRenderer::GetMaterialAtIndex(uint8_t p_index)
{
	return m_materials.at(p_index);
}

void WpCore::ECS::Components::CMaterialRenderer::RemoveMaterialAtIndex(uint8_t p_index)
{
	if (p_index < m_materials.size())
	{
		m_materials[p_index] = nullptr;;
	}
}

void WpCore::ECS::Components::CMaterialRenderer::RemoveMaterialByInstance(WpCore::Resources::Material& p_instance)
{
	for (uint8_t i = 0; i < m_materials.size(); ++i)
		if (m_materials[i] == &p_instance)
			m_materials[i] = nullptr;
}

void WpCore::ECS::Components::CMaterialRenderer::RemoveAllMaterials()
{
	for (uint8_t i = 0; i < m_materials.size(); ++i)
		m_materials[i] = nullptr;
}

const WpMaths::FMatrix4 & WpCore::ECS::Components::CMaterialRenderer::GetUserMatrix() const
{
	return m_userMatrix;
}

const WpCore::ECS::Components::CMaterialRenderer::MaterialList& WpCore::ECS::Components::CMaterialRenderer::GetMaterials() const
{
	return m_materials;
}

void WpCore::ECS::Components::CMaterialRenderer::SetVisibilityFlags(WpCore::Rendering::EVisibilityFlags p_flags)
{
	m_visibilityFlags = p_flags;
}

WpCore::Rendering::EVisibilityFlags WpCore::ECS::Components::CMaterialRenderer::GetVisibilityFlags() const
{
	return m_visibilityFlags;
}

bool WpCore::ECS::Components::CMaterialRenderer::HasVisibilityFlags(WpCore::Rendering::EVisibilityFlags p_flags) const
{
	return WpCore::Rendering::SatisfiesVisibility(m_visibilityFlags, p_flags);
}

void WpCore::ECS::Components::CMaterialRenderer::SetUserMatrixElement(uint32_t p_row, uint32_t p_column, float p_value)
{
	if (p_row < 4 && p_column < 4)
		m_userMatrix.data[4 * p_row + p_column] = p_value;
}

float WpCore::ECS::Components::CMaterialRenderer::GetUserMatrixElement(uint32_t p_row, uint32_t p_column) const
{
	if (p_row < 4 && p_column < 4)
		return m_userMatrix.data[4 * p_row + p_column];
	else
		return 0.0f;
}

void WpCore::ECS::Components::CMaterialRenderer::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	tinyxml2::XMLNode* materialsNode = p_doc.NewElement("materials");
	p_node->InsertEndChild(materialsNode);

	auto modelRenderer = owner.GetComponent<CModelRenderer>();
	uint8_t elementsToSerialize = modelRenderer->GetModel() ? (uint8_t)std::min(modelRenderer->GetModel()->GetMaterialNames().size(), (size_t)kMaxMaterialCount) : 0;

	for (uint8_t i = 0; i < elementsToSerialize; ++i)
	{
		WpCore::Helpers::Serializer::SerializeMaterial(p_doc, materialsNode, "material", m_materials[i]);
	}

	WpCore::Helpers::Serializer::SerializeUint32(p_doc, p_node, "visibility_flags", reinterpret_cast<uint32_t&>(m_visibilityFlags));
}

void WpCore::ECS::Components::CMaterialRenderer::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	tinyxml2::XMLNode* materialsRoot = p_node->FirstChildElement("materials");
	if (materialsRoot)
	{
		tinyxml2::XMLElement* currentMaterial = materialsRoot->FirstChildElement("material");

		uint8_t materialIndex = 0;

		while (currentMaterial)
		{
			if (auto material = Global::ServiceLocator::Get<ResourceManagement::MaterialManager>()[currentMaterial->GetText()])
				m_materials[materialIndex] = material;

			currentMaterial = currentMaterial->NextSiblingElement("material");
			++materialIndex;
		}
	}

	WpCore::Helpers::Serializer::DeserializeUint32(p_doc, p_node, "visibility_flags", reinterpret_cast<uint32_t&>(m_visibilityFlags));
}

void WpCore::ECS::Components::CMaterialRenderer::OnInspector(WpUI::Internal::WidgetContainer & p_root)
{
	using namespace WpCore::Helpers;
	using enum Rendering::EVisibilityFlags;

	auto drawVisibilityToggle = [this, &p_root](const std::string& p_flagName, Rendering::EVisibilityFlags p_flag) {
		GUIDrawer::DrawBoolean(
			p_root,
			std::format("Visibility: {}", p_flagName),
			[this, p_flag] { return IsFlagSet(m_visibilityFlags, p_flag); },
			[this, p_flag](bool p_value) {
				if (p_value) m_visibilityFlags |= p_flag;
				else m_visibilityFlags &= ~p_flag;
			}
		);
	};

	drawVisibilityToggle("Geometry", GEOMETRY);
	drawVisibilityToggle("Reflection", REFLECTION);
	drawVisibilityToggle("Shadow", SHADOW);

	p_root.CreateWidget<WpUI::Widgets::Visual::Separator>();

	for (uint8_t i = 0; i < kMaxMaterialCount; ++i)
	{
		const size_t before = p_root.GetWidgets().size();
		GUIDrawer::DrawMaterial(p_root, "Material", m_materials[i], nullptr);
		auto& widgets = p_root.GetWidgets();
		m_materialFields[i] = { widgets[before].first, widgets[before + 1].first };
		m_materialFields[i][0]->enabled = false;
		m_materialFields[i][1]->enabled = false;
	}

	// Invisible zero-height widget that syncs material field visibility each frame.
	// Running the sync here (inside Draw) guarantees widgets are always alive when accessed.
	auto syncFields = [this]()
	{
		const auto* modelRenderer = owner.GetComponent<CModelRenderer>();
		const auto* model = modelRenderer ? modelRenderer->GetModel() : nullptr;
		const auto* names = model ? &model->GetMaterialNames() : nullptr;
		const size_t count = names ? std::min(names->size(), static_cast<size_t>(kMaxMaterialCount)) : 0;

		for (uint8_t i = 0; i < kMaxMaterialCount; ++i)
		{
			const bool active = i < count;
			m_materialFields[i][0]->enabled = active;
			m_materialFields[i][1]->enabled = active;

			if (active)
			{
				static_cast<WpUI::Widgets::Texts::Text*>(m_materialFields[i][0])->content =
					std::format("Material [{}]: <{}>", i, (*names)[i]);
				static_cast<WpUI::Widgets::InputFields::AssetField*>(m_materialFields[i][1])->content =
					m_materials[i] ? m_materials[i]->path : std::string{};
			}
		}
	};

	auto& watcher = p_root.CreateWidget<ModelWatcher>();
	watcher.callback = syncFields;

	syncFields(); // initial population
}

void WpCore::ECS::Components::CMaterialRenderer::FillWithEmbeddedMaterials(bool p_overwriteExisting, WpCore::Resources::Material* p_fallbackMaterial)
{
	auto* modelRenderer = owner.GetComponent<CModelRenderer>();
	if (!modelRenderer)
	{
		return;
	}

	const auto* model = modelRenderer->GetModel();
	if (!model)
	{
		return;
	}

	auto& materialManager = Global::ServiceLocator::Get<ResourceManagement::MaterialManager>();

	const uint8_t materialCount = static_cast<uint8_t>(std::min(
		model->GetMaterialNames().size(),
		static_cast<size_t>(kMaxMaterialCount)
	));
	const size_t embeddedMaterialCount = model->GetEmbeddedMaterials().size();

	for (uint8_t i = 0; i < materialCount; ++i)
	{
		auto* currentMaterial = GetMaterialAtIndex(i);
		const bool shouldOverride = p_overwriteExisting || !currentMaterial;
		if (!shouldOverride)
		{
			continue;
		}

		if (i >= embeddedMaterialCount)
		{
			if (p_fallbackMaterial)
			{
				SetMaterialAtIndex(i, *p_fallbackMaterial);
			}
			else if (p_overwriteExisting)
			{
				RemoveMaterialAtIndex(i);
			}
			continue;
		}

		const auto embeddedMaterialPath = WpRendering::Resources::Parsers::MakeEmbeddedMaterialPath(model->path, i);
		if (auto* embeddedMaterial = materialManager.GetResource(embeddedMaterialPath))
		{
			SetMaterialAtIndex(i, *embeddedMaterial);
		}
		else if (p_fallbackMaterial)
		{
			SetMaterialAtIndex(i, *p_fallbackMaterial);
		}
		else if (p_overwriteExisting)
		{
			RemoveMaterialAtIndex(i);
		}
	}

	if (p_overwriteExisting)
	{
		for (uint8_t i = materialCount; i < kMaxMaterialCount; ++i)
		{
			RemoveMaterialAtIndex(i);
		}
	}
}

