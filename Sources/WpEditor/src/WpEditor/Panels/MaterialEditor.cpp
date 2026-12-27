/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpUI/Widgets/Layout/Group.h"
#include <WpCore/Helpers/GUIDrawer.h>
#include <WpCore/Resources/Loaders/MaterialLoader.h>

#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Panels/AssetView.h>
#include <WpEditor/Panels/MaterialEditor.h>

#include <WpRendering/Resources/Parsers/EmbeddedAssetPath.h>
#include <WpTools/Utils/SystemCalls.h>

#include <WpUI/Styling/Style.h>
#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/Layout/Columns.h>
#include <WpUI/Widgets/Layout/GroupCollapsable.h>
#include <WpUI/Widgets/Selection/ComboBox.h>
#include <WpUI/Widgets/Visual/Separator.h>

using namespace WpUI::Panels;
using namespace WpUI::Widgets;
using namespace WpCore::Helpers;

namespace
{
	std::string FormatPropertyName(const std::string& p_string)
	{
		std::string result;
		std::string formattedInput = p_string;

		if (formattedInput.rfind("u_", 0) == 0 || formattedInput.rfind("U_", 0) == 0)
		{
			formattedInput = formattedInput.substr(2);
		}

		std::string capsChars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

		bool first = true;
		bool capsNext = false;

		for (char c : formattedInput)
		{
			if (first || capsNext)
			{
				c = toupper(c);
				first = false;
				capsNext = false;
			}

			if (c == '_')
			{
				c = ' ';
				capsNext = true;
			}

			if (std::find(capsChars.begin(), capsChars.end(), c) != capsChars.end())
				result.push_back(' ');

			result.push_back(c);
		}

		return result;
	}

	bool IsReadyOnlyMaterial(const WpCore::Resources::Material& p_material)
	{
		return
			p_material.path.starts_with(":") || // check if the material is an engine material
			WpRendering::Resources::Parsers::ParseEmbeddedAssetPath(p_material.path).has_value();
	}
}

WpEditor::Panels::MaterialEditor::MaterialEditor(
	const std::string& p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings
) :
	PanelWindow(p_title, p_opened, p_windowSettings)
{
	CreateHeaderButtons();
	CreateWidget<Visual::Separator>();
	CreateMaterialSelector();
	m_settings = &CreateWidget<Layout::Group>();
	CreateShaderSelector();
	CreateMaterialSettings();
	CreateMaterialFeatures();
	CreateMaterialProperties();

	m_settings->enabled = false;
	m_materialProperties->enabled = false;

	m_materialDroppedEvent += std::bind(&MaterialEditor::OnMaterialDropped, this);
	m_shaderDroppedEvent += std::bind(&MaterialEditor::OnShaderDropped, this);
}

void WpEditor::Panels::MaterialEditor::Refresh()
{
	if (m_target)
		SetTarget(*m_target);
}

void WpEditor::Panels::MaterialEditor::SetTarget(WpCore::Resources::Material & p_newTarget)
{
	m_target = &p_newTarget;
	m_targetMaterialText->content = m_target->path;
	OnMaterialDropped();
}

WpCore::Resources::Material * WpEditor::Panels::MaterialEditor::GetTarget() const
{
	return m_target;
}

void WpEditor::Panels::MaterialEditor::RemoveTarget()
{
	m_target = nullptr;
	m_targetMaterialText->content.clear();
	OnMaterialDropped();
}

void WpEditor::Panels::MaterialEditor::Preview()
{
	auto& assetView = EDITOR_PANEL(Panels::AssetView, "Asset View");

	if (m_target)
	{
		assetView.SetResource(m_target);
	}

	assetView.Open();
}

void WpEditor::Panels::MaterialEditor::Reset()
{
	if (m_target && m_shader)
	{
		m_target->SetShader(nullptr);
		OnShaderDropped();
	}
}

void WpEditor::Panels::MaterialEditor::OnMaterialDropped()
{
	disabled = m_target && IsReadyOnlyMaterial(*m_target);
	m_settings->enabled = m_target; // Enable m_settings group if the target material is non-null

	if (m_settings->enabled)
	{
		GenerateMaterialSettingsContent();
		const auto shader = m_target->GetShader();
		m_shaderText->content = shader ? shader->path : std::string{};
		m_shader = m_target->GetShader();
	}
	else
	{
		m_materialSettingsColumns->RemoveAllWidgets();
	}

	m_materialProperties->enabled = false;
	m_materialPropertiesColumns->RemoveAllWidgets();

	if (m_target && m_target->GetShader())
	{
		OnShaderDropped();
	}
}

void WpEditor::Panels::MaterialEditor::OnShaderDropped()
{
	m_materialProperties->enabled = m_shader; // Enable m_shaderSettings group if the shader of the target material is non-null
	m_editShaderButton->disabled = m_shader == nullptr;
	m_compileShaderButton->disabled = m_shader == nullptr;

	if (m_shader != m_target->GetShader())
	{
		m_target->SetShader(m_shader);
	}

	if (m_materialProperties->enabled)
	{
		GenerateMaterialPropertiesContent();
		GenerateMaterialFeaturesContent();
	}
	else
	{
		m_materialPropertiesColumns->RemoveAllWidgets();
		m_materialFeaturesColumns->RemoveAllWidgets();
	}
}

void WpEditor::Panels::MaterialEditor::CreateHeaderButtons()
{
	auto& saveButton = CreateWidget<Buttons::Button>("Save");
	saveButton.backgroundColor = WPUI_STYLE(SuccessButton);
	saveButton.hoveredBackgroundColor = WPUI_STYLE(SuccessButtonHovered);
	saveButton.clickedBackgroundColor = WPUI_STYLE(SuccessButtonActive);
	saveButton.tooltip = "Save the current material to file";
	saveButton.lineBreak = false;
	saveButton.ClickedEvent += [this] {
		if (m_target)
		{
			WpCore::Resources::Loaders::MaterialLoader::Save(*m_target, EDITOR_EXEC(GetRealPath(m_target->path)));
		}
	};

	auto& reloadButton = CreateWidget<Buttons::Button>("Reload");
	reloadButton.neverDisabled = true;
	reloadButton.tooltip = "Reload the current material from file";
	reloadButton.lineBreak = false;
	reloadButton.ClickedEvent += [this] {
		if (m_target)
		{
			WpCore::Resources::Loaders::MaterialLoader::Reload(*m_target, EDITOR_EXEC(GetRealPath(m_target->path)));
		}

		OnMaterialDropped();
	};

	auto& compileButton = CreateWidget<Buttons::Button>("Compile");
	m_compileShaderButton = &compileButton;
	compileButton.neverDisabled = true;
	compileButton.tooltip = "Compile the shader of the current material";
	compileButton.lineBreak = false;
	compileButton.ClickedEvent += [this] {
		if (m_target)
		{
			if (const auto shader = m_target->GetShader())
			{
				EDITOR_EXEC(CompileShader(*shader));
			}
		}
	};

	auto& editShaderButton = CreateWidget<Buttons::Button>("Edit Shader");
	m_editShaderButton = &editShaderButton;
	editShaderButton.tooltip = "Edit the shader of the current material";
	editShaderButton.lineBreak = false;
	editShaderButton.ClickedEvent += [this] {
		if (m_target)
		{
			if (const auto shader = m_target->GetShader())
			{
				const auto shaderFilePath = EDITOR_EXEC(GetRealPath(shader->path));
				WpTools::Utils::SystemCalls::OpenFile(shaderFilePath);
			}
		}
	};

	auto& previewButton = CreateWidget<Buttons::Button>("Preview");
	previewButton.neverDisabled = true;
	previewButton.tooltip = "Preview the current material in the Asset View";
	previewButton.lineBreak = false;
	previewButton.ClickedEvent += std::bind(&MaterialEditor::Preview, this);

	auto& resetButton = CreateWidget<Buttons::Button>("Reset");
	resetButton.backgroundColor = WPUI_STYLE(DangerButton);
	resetButton.hoveredBackgroundColor = WPUI_STYLE(DangerButtonHovered);
	resetButton.clickedBackgroundColor = WPUI_STYLE(DangerButtonActive);
	resetButton.tooltip = "Reset the current material to its default state";
	resetButton.ClickedEvent += std::bind(&MaterialEditor::Reset, this);
}

void WpEditor::Panels::MaterialEditor::CreateMaterialSelector()
{
	auto& columns = CreateWidget<WpUI::Widgets::Layout::Columns<2>>();
	columns.widths[0] = 150 * WPUI_SCALE;
	m_targetMaterialText = &GUIDrawer::DrawMaterial(columns, "Material", m_target, &m_materialDroppedEvent);
	const auto& widgets = columns.GetWidgets();
	widgets[widgets.size() - 1].first->neverDisabled = true;
	widgets[widgets.size() - 2].first->neverDisabled = true;
}

void WpEditor::Panels::MaterialEditor::CreateShaderSelector()
{
	auto& columns = m_settings->CreateWidget<WpUI::Widgets::Layout::Columns<2>>();
	columns.widths[0] = 150 * WPUI_SCALE;
	m_shaderText = &GUIDrawer::DrawShader(columns, "Shader", m_shader, &m_shaderDroppedEvent);
}

void WpEditor::Panels::MaterialEditor::CreateMaterialSettings()
{
	m_materialPipelineState = &m_settings->CreateWidget<Layout::GroupCollapsable>("Pipeline State");
	m_materialPipelineState->neverDisabled = true;
	m_materialPipelineStateColumns = &m_materialPipelineState->CreateWidget<WpUI::Widgets::Layout::Columns<2>>();
	m_materialPipelineStateColumns->widths[0] = 150 * WPUI_SCALE;

	m_materialSettings = &m_settings->CreateWidget<Layout::GroupCollapsable>("Settings");
	m_materialSettings->neverDisabled = true;
	m_materialSettingsColumns = &m_materialSettings->CreateWidget<WpUI::Widgets::Layout::Columns<2>>();
	m_materialSettingsColumns->widths[0] = 150 * WPUI_SCALE;
}

void WpEditor::Panels::MaterialEditor::CreateMaterialFeatures()
{
	m_materialFeatures = &m_settings->CreateWidget<Layout::GroupCollapsable>("Features");
	m_materialFeatures->neverDisabled = true;
	m_materialFeaturesColumns = &m_materialFeatures->CreateWidget<WpUI::Widgets::Layout::Columns<2>>();
	m_materialFeaturesColumns->widths[0] = 150 * WPUI_SCALE;
}

void WpEditor::Panels::MaterialEditor::CreateMaterialProperties()
{
	m_materialProperties = &m_settings->CreateWidget<Layout::GroupCollapsable>("Properties");
	m_materialProperties->neverDisabled = true;
	m_materialPropertiesColumns = &m_materialProperties->CreateWidget<WpUI::Widgets::Layout::Columns<2>>();
	m_materialPropertiesColumns->widths[0] = 150 * WPUI_SCALE;
}

void WpEditor::Panels::MaterialEditor::GenerateMaterialSettingsContent()
{
	m_materialSettingsColumns->RemoveAllWidgets(); // Ensure that the m_shaderSettingsColumns is empty
	m_materialPipelineStateColumns->RemoveAllWidgets(); // Ensure that the m_materialADvancedSettingsColumns is empty

	GUIDrawer::DrawBoolean(*m_materialPipelineStateColumns, "Blendable", std::bind(&WpCore::Resources::Material::IsBlendable, m_target), std::bind(&WpCore::Resources::Material::SetBlendable, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialPipelineStateColumns, "Back-face Culling", std::bind(&WpCore::Resources::Material::HasBackfaceCulling, m_target), std::bind(&WpCore::Resources::Material::SetBackfaceCulling, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialPipelineStateColumns, "Front-face Culling", std::bind(&WpCore::Resources::Material::HasFrontfaceCulling, m_target), std::bind(&WpCore::Resources::Material::SetFrontfaceCulling, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialPipelineStateColumns, "Depth Test", std::bind(&WpCore::Resources::Material::HasDepthTest, m_target), std::bind(&WpCore::Resources::Material::SetDepthTest, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialPipelineStateColumns, "Depth Writing", std::bind(&WpCore::Resources::Material::HasDepthWriting, m_target), std::bind(&WpCore::Resources::Material::SetDepthWriting, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialPipelineStateColumns, "Color Writing", std::bind(&WpCore::Resources::Material::HasColorWriting, m_target), std::bind(&WpCore::Resources::Material::SetColorWriting, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialSettingsColumns, "Shadow Casting", std::bind(&WpCore::Resources::Material::IsShadowCaster, m_target), std::bind(&WpCore::Resources::Material::SetCastShadows, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialSettingsColumns, "Shadow Receiving", std::bind(&WpCore::Resources::Material::IsShadowReceiver, m_target), std::bind(&WpCore::Resources::Material::SetReceiveShadows, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialSettingsColumns, "Reflection Capture", std::bind(&WpCore::Resources::Material::IsCapturedByReflectionProbes, m_target), std::bind(&WpCore::Resources::Material::SetCapturedByReflectionProbes, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialSettingsColumns, "Reflection Receiving", std::bind(&WpCore::Resources::Material::IsReflectionReceiver, m_target), std::bind(&WpCore::Resources::Material::SetReceiveReflections, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialSettingsColumns, "User Interface", std::bind(&WpCore::Resources::Material::IsUserInterface, m_target), std::bind(&WpCore::Resources::Material::SetUserInterface, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialSettingsColumns, "Orthographic Support", std::bind(&WpCore::Resources::Material::SupportsOrthographic, m_target), std::bind(&WpCore::Resources::Material::SetOrthographicSupport, m_target, std::placeholders::_1));
	GUIDrawer::DrawBoolean(*m_materialSettingsColumns, "Perspective Support", std::bind(&WpCore::Resources::Material::SupportsPerspective, m_target), std::bind(&WpCore::Resources::Material::SetPerspectiveSupport, m_target, std::placeholders::_1));
	GUIDrawer::DrawScalar<int>(*m_materialSettingsColumns, "GPU Instances", std::bind(&WpCore::Resources::Material::GetGPUInstances, m_target), std::bind(&WpCore::Resources::Material::SetGPUInstances, m_target, std::placeholders::_1), 1.0f, 0, 100000);
	GUIDrawer::DrawScalar<int>(*m_materialSettingsColumns, "Draw Order", std::bind(&WpCore::Resources::Material::GetDrawOrder, m_target), std::bind(&WpCore::Resources::Material::SetDrawOrder, m_target, std::placeholders::_1), 1.0f, 0, 100000);
}

void WpEditor::Panels::MaterialEditor::GenerateMaterialFeaturesContent()
{
	m_materialFeaturesColumns->RemoveAllWidgets();

	if (m_target && m_target->GetShader())
	{
		auto shader = m_target->GetShader();

		auto& features = shader->GetFeatures();
		for (const auto& feature : features)
		{
			GUIDrawer::DrawBoolean(
				*m_materialFeaturesColumns,
				feature,
				[this, feature]() -> bool {
					return m_target->HasFeature(feature);
				},
				[this, feature](bool p_enabled) {
					if (p_enabled)
					{
						m_target->AddFeature(feature);
						GenerateMaterialPropertiesContent();
					}
					else
					{
						m_target->RemoveFeature(feature);
						GenerateMaterialPropertiesContent();
					}
				}
			);
		}
	}
}

void WpEditor::Panels::MaterialEditor::GenerateMaterialPropertiesContent()
{
	using namespace WpRendering::Settings;
	using namespace WpRendering::Resources;

	m_materialPropertiesColumns->RemoveAllWidgets(); // Ensure that the m_shaderSettingsColumns is empty

	if (!m_target->HasShader())
	{
		return;
	}

	std::multimap<
		int,
		std::pair<
		std::string,
		std::reference_wrapper<WpRendering::Data::MaterialPropertyType>
		>
	> sortedProperties;

	std::unordered_set<std::string> usedProperties;

	auto typeIndexVisitor = [&](auto& arg) -> uint32_t {
		using T = std::decay_t<decltype(arg)>;

		if constexpr (std::is_same_v<T, Texture*>) return 0;
		else if constexpr (std::is_same_v<T, WpMaths::FVector4>) return 1;
		else if constexpr (std::is_same_v<T, WpMaths::FVector3>) return 2;
		else if constexpr (std::is_same_v<T, WpMaths::FVector2>) return 3;
		else if constexpr (std::is_same_v<T, float>) return 4;
		else if constexpr (std::is_same_v<T, int>) return 5;
		if constexpr (std::is_same_v<T, bool>) return 6;
		return ~static_cast<uint32_t>(0UL);
	};

	for (auto& [name, prop] : m_target->GetProperties())
	{
		for (const auto& pass : m_target->GetShader()->GetPasses())
		{
			if (auto variant = m_target->GetVariant(pass); !variant || !variant->GetUniform(name).has_value())
			{
				// This property isn't used in the shader program, so skip it
				continue;
			}

			// Uniforms starting with '_' are internal (private), so not exposed
			if (name.length() == 0 || name[0] == '_')
			{
				continue;
			}

			// Skip properties that already got added (e.g. if they are used in multiple passes)
			if (usedProperties.contains(name))
			{
				continue;
			}

			usedProperties.insert(name);

			sortedProperties.emplace(
				std::visit(typeIndexVisitor, prop.value),
				std::pair<std::string, std::reference_wrapper<WpRendering::Data::MaterialPropertyType>>{
					name,
					std::ref(prop.value)
				}
			);
		}
	}

	for (auto& [index, propInfo] : sortedProperties)
	{
		const auto& name = propInfo.first;
		auto& prop = propInfo.second.get();

		const auto formattedType = FormatPropertyName(name);

		// Create a visitor to handle each type in the variant
		auto drawVisitor = [&](auto& arg) {
			using T = std::decay_t<decltype(arg)>;

			if constexpr (std::is_same_v<T, bool>)
			{
				GUIDrawer::DrawBoolean(*m_materialPropertiesColumns, formattedType, arg);
			}
			else if constexpr (std::is_same_v<T, int>)
			{
				GUIDrawer::DrawScalar<int>(*m_materialPropertiesColumns, formattedType, arg);
			}
			else if constexpr (std::is_same_v<T, float>)
			{
				GUIDrawer::DrawScalar<float>(*m_materialPropertiesColumns, formattedType, arg, 0.01f, GUIDrawer::_MIN_FLOAT, GUIDrawer::_MAX_FLOAT);
			}
			else if constexpr (std::is_same_v<T, WpMaths::FVector2>)
			{
				GUIDrawer::DrawVec2(*m_materialPropertiesColumns, formattedType, arg, 0.01f, GUIDrawer::_MIN_FLOAT, GUIDrawer::_MAX_FLOAT);
			}
			else if constexpr (std::is_same_v<T, WpMaths::FVector3>)
			{
				GUIDrawer::DrawHybridVec3(*m_materialPropertiesColumns, formattedType, arg, 0.01f, GUIDrawer::_MIN_FLOAT, GUIDrawer::_MAX_FLOAT);
			}
			else if constexpr (std::is_same_v<T, WpMaths::FVector4>)
			{
				GUIDrawer::DrawHybridVec4(*m_materialPropertiesColumns, formattedType, arg, 0.01f, GUIDrawer::_MIN_FLOAT, GUIDrawer::_MAX_FLOAT);
			}
			else if constexpr (std::is_same_v<T, Texture*>)
			{
				GUIDrawer::DrawTexture(*m_materialPropertiesColumns, formattedType, arg);
			}
			// No UI for WpRendering::Graphics::Texture* since it's not handled in the original code
			};

		// Apply the visitor to the variant
		std::visit(drawVisitor, prop);
	}
}
