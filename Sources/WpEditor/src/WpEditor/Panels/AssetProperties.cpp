/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpCore/ResourceManagement/MaterialManager.h"
#include <filesystem>

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Helpers/GUIDrawer.h>
#include <WpCore/ResourceManagement/ModelManager.h>
#include <WpCore/ResourceManagement/TextureManager.h>

#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Panels/AssetProperties.h>
#include <WpEditor/Panels/AssetView.h>
#include <WpEditor/Panels/Inspector.h>
#include <WpEditor/Panels/MaterialEditor.h>

#include <WpTools/Utils/PathParser.h>
#include <WpTools/Utils/SizeConverter.h>

#include <WpUI/Styling/Style.h>
#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Layout/GroupCollapsable.h>
#include <WpUI/Widgets/Layout/NewLine.h>
#include <WpUI/Widgets/Selection/ComboBox.h>
#include <WpUI/Widgets/Visual/Separator.h>

namespace
{
	bool IsReadOnlyAsset(const std::string& p_path)
	{
		return p_path.starts_with(":");
	}
}

WpEditor::Panels::AssetProperties::AssetProperties
(
	const std::string& p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings
) :
	PanelWindow(p_title, p_opened, p_windowSettings)
{
	m_targetChanged += [this]() { SetTarget(m_assetSelector->content); };

	CreateHeaderButtons();

	m_headerSeparator = &CreateWidget<WpUI::Widgets::Visual::Separator>();
	m_headerSeparator->enabled = false;

	CreateAssetSelector();

	m_settings = &CreateWidget<WpUI::Widgets::Layout::GroupCollapsable>("Settings");
	m_settings->neverDisabled = true;
	m_settingsColumns = &m_settings->CreateWidget<WpUI::Widgets::Layout::Columns<2>>();
	m_settingsColumns->widths[0] = 150 * WPUI_SCALE;

	m_info = &CreateWidget<WpUI::Widgets::Layout::GroupCollapsable>("Info");
	m_info->neverDisabled = true;
	m_infoColumns = &m_info->CreateWidget<WpUI::Widgets::Layout::Columns<2>>();
	m_infoColumns->widths[0] = 150 * WPUI_SCALE;

	m_settings->enabled = m_info->enabled = false;
}

void WpEditor::Panels::AssetProperties::SetTarget(const std::string& p_path)
{
	disabled = IsReadOnlyAsset(p_path);

	m_resource = p_path == "" ? p_path : EDITOR_EXEC(GetResourcePath(p_path));

	if (m_assetSelector)
	{
		m_assetSelector->content = m_resource;
	}

	Refresh();
}

void WpEditor::Panels::AssetProperties::Refresh()
{
	m_metadata.reset(new WpTools::Filesystem::IniFile(EDITOR_EXEC(GetRealPath(m_resource)) + ".meta"));

	CreateSettings();
	CreateInfo();

	m_applyButton->enabled = m_settings->enabled;
	m_resetButton->enabled = m_settings->enabled;
	m_revertButton->enabled = m_settings->enabled;

	switch (WpTools::Utils::PathParser::GetFileType(m_resource))
	{
	case WpTools::Utils::PathParser::EFileType::MODEL:
	case WpTools::Utils::PathParser::EFileType::TEXTURE:
	case WpTools::Utils::PathParser::EFileType::MATERIAL:
		m_previewButton->enabled = true;
		break;
	default:
		m_previewButton->enabled = false;
		break;
	}

	// Enables the header separator (And the line break) if at least one button is enabled
	m_headerSeparator->enabled = m_applyButton->enabled || m_resetButton->enabled || m_revertButton->enabled || m_previewButton->enabled;
	m_headerLineBreak->enabled = m_headerSeparator->enabled;
}

void WpEditor::Panels::AssetProperties::Preview()
{
	auto& assetView = EDITOR_PANEL(WpEditor::Panels::AssetView, "Asset View");

	const auto fileType = WpTools::Utils::PathParser::GetFileType(m_resource);

	if (fileType == WpTools::Utils::PathParser::EFileType::MODEL)
	{
		if (auto resource = WPSERVICE(WpCore::ResourceManagement::ModelManager).GetResource(m_resource))
		{
			assetView.SetResource(resource);
		}
	}
	else if (fileType == WpTools::Utils::PathParser::EFileType::TEXTURE)
	{
		if (auto resource = WPSERVICE(WpCore::ResourceManagement::TextureManager).GetResource(m_resource))
		{
			assetView.SetResource(resource);
		}
	}
	else if (fileType == WpTools::Utils::PathParser::EFileType::MATERIAL)
	{
		if (auto resource = WPSERVICE(WpCore::ResourceManagement::MaterialManager).GetResource(m_resource))
		{
			assetView.SetResource(resource);
		}
	}

	assetView.Open();
}

void WpEditor::Panels::AssetProperties::CreateHeaderButtons()
{
	m_applyButton = &CreateWidget<WpUI::Widgets::Buttons::Button>("Apply");
	m_applyButton->backgroundColor = WPUI_STYLE(SuccessButton);
	m_applyButton->hoveredBackgroundColor = WPUI_STYLE(SuccessButtonHovered);
	m_applyButton->clickedBackgroundColor = WPUI_STYLE(SuccessButtonActive);
	m_applyButton->tooltip = "Save changes and reimport the asset with the new settings";
	m_applyButton->enabled = false;
	m_applyButton->lineBreak = false;
	m_applyButton->ClickedEvent += std::bind(&AssetProperties::Apply, this);

	m_revertButton = &CreateWidget<WpUI::Widgets::Buttons::Button>("Revert");
	m_revertButton->tooltip = "Reload the last saved settings from the asset property file";
	m_revertButton->enabled = false;
	m_revertButton->lineBreak = false;
	m_revertButton->ClickedEvent += [this] { SetTarget(m_resource); };

	m_previewButton = &CreateWidget<WpUI::Widgets::Buttons::Button>("Preview");
	m_previewButton->neverDisabled = true;
	m_previewButton->tooltip = "Preview the asset in the Asset View";
	m_previewButton->enabled = false;
	m_previewButton->lineBreak = false;
	m_previewButton->ClickedEvent += std::bind(&AssetProperties::Preview, this);

	m_resetButton = &CreateWidget<WpUI::Widgets::Buttons::Button>("Reset");
	m_resetButton->tooltip = "Reset all settings to default values";
	m_resetButton->backgroundColor = WPUI_STYLE(DangerButton);
	m_resetButton->hoveredBackgroundColor = WPUI_STYLE(DangerButtonHovered);
	m_resetButton->clickedBackgroundColor = WPUI_STYLE(DangerButtonActive);
	m_resetButton->enabled = false;
	m_resetButton->lineBreak = false;
	m_resetButton->ClickedEvent += [this] {
		m_metadata->RemoveAll();
		CreateSettings();
	};

	m_headerLineBreak = &CreateWidget<WpUI::Widgets::Layout::NewLine>();
	m_headerLineBreak->enabled = false;
}

void WpEditor::Panels::AssetProperties::CreateAssetSelector()
{
	auto& columns = CreateWidget<WpUI::Widgets::Layout::Columns<2>>();
	columns.widths[0] = 150 * WPUI_SCALE;
	m_assetSelector = &WpCore::Helpers::GUIDrawer::DrawAsset(columns, "Target", m_resource, &m_targetChanged);
	const auto& widgets = columns.GetWidgets();
	widgets[widgets.size() - 1].first->neverDisabled = true;
	widgets[widgets.size() - 2].first->neverDisabled = true;
}

void WpEditor::Panels::AssetProperties::CreateSettings()
{
	m_settingsColumns->RemoveAllWidgets();

	const auto fileType = WpTools::Utils::PathParser::GetFileType(m_resource);

	m_settings->enabled = true;

	if (fileType == WpTools::Utils::PathParser::EFileType::MODEL)
	{
		CreateModelSettings();
	}
	else if (fileType == WpTools::Utils::PathParser::EFileType::TEXTURE)
	{
		CreateTextureSettings();
	}
	else
	{
		m_settings->enabled = false;
	}
}

void WpEditor::Panels::AssetProperties::CreateInfo()
{
	const auto realPath = EDITOR_EXEC(GetRealPath(m_resource));

	m_infoColumns->RemoveAllWidgets();

	if (std::filesystem::exists(realPath))
	{
		m_info->enabled = true;

		WpCore::Helpers::GUIDrawer::CreateTitle(*m_infoColumns, "Path");
		m_infoColumns->CreateWidget<WpUI::Widgets::Texts::Text>(realPath);

		WpCore::Helpers::GUIDrawer::CreateTitle(*m_infoColumns, "Size");
		const auto [size, unit] = WpTools::Utils::SizeConverter::ConvertToOptimalUnit(static_cast<float>(std::filesystem::file_size(realPath)), WpTools::Utils::SizeConverter::ESizeUnit::BYTE);
		m_infoColumns->CreateWidget<WpUI::Widgets::Texts::Text>(std::to_string(size) + " " + WpTools::Utils::SizeConverter::UnitToString(unit));

		WpCore::Helpers::GUIDrawer::CreateTitle(*m_infoColumns, "Metadata");
		m_infoColumns->CreateWidget<WpUI::Widgets::Texts::Text>(std::filesystem::exists(realPath + ".meta") ? "Yes" : "No");
	}
	else
	{
		m_info->enabled = false;
	}
}

#define MODEL_FLAG_ENTRY(setting) WpCore::Helpers::GUIDrawer::DrawBoolean(*m_settingsColumns, setting, [&]() { return m_metadata->Get<bool>(setting); }, [&](bool value) { m_metadata->Set<bool>(setting, value); })

void WpEditor::Panels::AssetProperties::CreateModelSettings()
{
	m_metadata->Add("GENERATE_EMBEDDED_ASSETS", true);
	m_metadata->Add("CALC_TANGENT_SPACE", true);
	m_metadata->Add("JOIN_IDENTICAL_VERTICES", true);
	m_metadata->Add("MAKE_LEFT_HANDED", false);
	m_metadata->Add("TRIANGULATE", true);
	m_metadata->Add("REMOVE_COMPONENT", false);
	m_metadata->Add("GEN_NORMALS", false);
	m_metadata->Add("GEN_SMOOTH_NORMALS", true);
	m_metadata->Add("SPLIT_LARGE_MESHES", false);
	m_metadata->Add("PRE_TRANSFORM_VERTICES", false);
	m_metadata->Add("LIMIT_BONE_WEIGHTS", true);
	m_metadata->Add("VALIDATE_DATA_STRUCTURE", false);
	m_metadata->Add("IMPROVE_CACHE_LOCALITY", true);
	m_metadata->Add("REMOVE_REDUNDANT_MATERIALS", false);
	m_metadata->Add("FIX_INFACING_NORMALS", false);
	m_metadata->Add("SORT_BY_PTYPE", false);
	m_metadata->Add("FIND_DEGENERATES", false);
	m_metadata->Add("FIND_INVALID_DATA", true);
	m_metadata->Add("GEN_UV_COORDS", true);
	m_metadata->Add("TRANSFORM_UV_COORDS", false);
	m_metadata->Add("FIND_INSTANCES", true);
	m_metadata->Add("OPTIMIZE_MESHES", true);
	m_metadata->Add("OPTIMIZE_GRAPH", true);
	m_metadata->Add("FLIP_UVS", false);
	m_metadata->Add("FLIP_WINDING_ORDER", false);
	m_metadata->Add("SPLIT_BY_BONE_COUNT", false);
	m_metadata->Add("DEBONE", false);
	m_metadata->Add("GLOBAL_SCALE", true);
	m_metadata->Add("EMBED_TEXTURES", false);
	m_metadata->Add("FORCE_GEN_NORMALS", false);
	m_metadata->Add("DROP_NORMALS", false);
	m_metadata->Add("GEN_BOUNDING_BOXES", false);

	MODEL_FLAG_ENTRY("GENERATE_EMBEDDED_ASSETS");
	MODEL_FLAG_ENTRY("CALC_TANGENT_SPACE");
	MODEL_FLAG_ENTRY("JOIN_IDENTICAL_VERTICES");
	MODEL_FLAG_ENTRY("MAKE_LEFT_HANDED");
	MODEL_FLAG_ENTRY("TRIANGULATE");
	MODEL_FLAG_ENTRY("REMOVE_COMPONENT");
	MODEL_FLAG_ENTRY("GEN_NORMALS");
	MODEL_FLAG_ENTRY("GEN_SMOOTH_NORMALS");
	MODEL_FLAG_ENTRY("SPLIT_LARGE_MESHES");
	MODEL_FLAG_ENTRY("PRE_TRANSFORM_VERTICES");
	MODEL_FLAG_ENTRY("LIMIT_BONE_WEIGHTS");
	MODEL_FLAG_ENTRY("VALIDATE_DATA_STRUCTURE");
	MODEL_FLAG_ENTRY("IMPROVE_CACHE_LOCALITY");
	MODEL_FLAG_ENTRY("REMOVE_REDUNDANT_MATERIALS");
	MODEL_FLAG_ENTRY("FIX_INFACING_NORMALS");
	MODEL_FLAG_ENTRY("SORT_BY_PTYPE");
	MODEL_FLAG_ENTRY("FIND_DEGENERATES");
	MODEL_FLAG_ENTRY("FIND_INVALID_DATA");
	MODEL_FLAG_ENTRY("GEN_UV_COORDS");
	MODEL_FLAG_ENTRY("TRANSFORM_UV_COORDS");
	MODEL_FLAG_ENTRY("FIND_INSTANCES");
	MODEL_FLAG_ENTRY("OPTIMIZE_MESHES");
	MODEL_FLAG_ENTRY("OPTIMIZE_GRAPH");
	MODEL_FLAG_ENTRY("FLIP_UVS");
	MODEL_FLAG_ENTRY("FLIP_WINDING_ORDER");
	MODEL_FLAG_ENTRY("SPLIT_BY_BONE_COUNT");
	MODEL_FLAG_ENTRY("DEBONE");
	MODEL_FLAG_ENTRY("GLOBAL_SCALE");
	MODEL_FLAG_ENTRY("EMBED_TEXTURES");
	MODEL_FLAG_ENTRY("FORCE_GEN_NORMALS");
	MODEL_FLAG_ENTRY("DROP_NORMALS");
	MODEL_FLAG_ENTRY("GEN_BOUNDING_BOXES");
};

void WpEditor::Panels::AssetProperties::CreateTextureSettings()
{
	using namespace WpRendering::Settings;
	using namespace WpRendering::Types;

	const std::string kMinFilter = "MIN_FILTER";
	const std::string kMagFilter = "MAG_FILTER";
	const std::string kHorizontalWrap = "HORIZONTAL_WRAP";
	const std::string kVerticalWrap = "VERTICAL_WRAP";
	const std::string kEnableMipmapping = "ENABLE_MIPMAPPING";

	m_metadata->Add(kMinFilter, static_cast<int>(ETextureFilteringMode::LINEAR_MIPMAP_LINEAR));
	m_metadata->Add(kMagFilter, static_cast<int>(ETextureFilteringMode::LINEAR));
	m_metadata->Add(kHorizontalWrap, static_cast<int>(ETextureWrapMode::REPEAT));
	m_metadata->Add(kVerticalWrap, static_cast<int>(ETextureWrapMode::REPEAT));
	m_metadata->Add(kEnableMipmapping, true);

	const auto filteringModes = std::map<int, std::string>{
		{static_cast<int>(ETextureFilteringMode::NEAREST), "NEAREST"},
		{static_cast<int>(ETextureFilteringMode::LINEAR), "LINEAR"},
		{static_cast<int>(ETextureFilteringMode::NEAREST_MIPMAP_NEAREST), "NEAREST_MIPMAP_NEAREST"},
		{static_cast<int>(ETextureFilteringMode::LINEAR_MIPMAP_LINEAR), "LINEAR_MIPMAP_LINEAR"},
		{static_cast<int>(ETextureFilteringMode::LINEAR_MIPMAP_NEAREST), "LINEAR_MIPMAP_NEAREST"},
		{static_cast<int>(ETextureFilteringMode::NEAREST_MIPMAP_LINEAR), "NEAREST_MIPMAP_LINEAR"}
	};

	WpCore::Helpers::GUIDrawer::CreateTitle(*m_settingsColumns, kMinFilter);
	auto& minFilter = m_settingsColumns->CreateWidget<WpUI::Widgets::Selection::ComboBox>(m_metadata->Get<int>(kMinFilter));
	minFilter.choices = filteringModes;
	minFilter.ValueChangedEvent += [this, kMinFilter](int p_choice) {
		m_metadata->Set(kMinFilter, p_choice);
	};

	WpCore::Helpers::GUIDrawer::CreateTitle(*m_settingsColumns, kMagFilter);
	auto& magFilter = m_settingsColumns->CreateWidget<WpUI::Widgets::Selection::ComboBox>(m_metadata->Get<int>(kMagFilter));
	magFilter.choices = filteringModes;
	magFilter.ValueChangedEvent += [this, kMagFilter](int p_choice) {
		m_metadata->Set(kMagFilter, p_choice);
	};

	const auto wrapModes = std::map<int, std::string>{
		{static_cast<int>(ETextureWrapMode::REPEAT), "REPEAT"},
		{static_cast<int>(ETextureWrapMode::CLAMP_TO_EDGE), "CLAMP_TO_EDGE"},
		{static_cast<int>(ETextureWrapMode::CLAMP_TO_BORDER), "CLAMP_TO_BORDER"},
		{static_cast<int>(ETextureWrapMode::MIRRORED_REPEAT), "MIRRORED_REPEAT" },
		{static_cast<int>(ETextureWrapMode::MIRROR_CLAMP_TO_EDGE), "MIRROR_CLAMP_TO_EDGE"}
	};

	WpCore::Helpers::GUIDrawer::CreateTitle(*m_settingsColumns, kHorizontalWrap);
	auto& horizontalWrap = m_settingsColumns->CreateWidget<WpUI::Widgets::Selection::ComboBox>(m_metadata->Get<int>(kHorizontalWrap));
	horizontalWrap.choices = wrapModes;
	horizontalWrap.ValueChangedEvent += [this, kHorizontalWrap](int p_choice) {
		m_metadata->Set(kHorizontalWrap, p_choice);
	};

	WpCore::Helpers::GUIDrawer::CreateTitle(*m_settingsColumns, kVerticalWrap);
	auto& verticalWrap = m_settingsColumns->CreateWidget<WpUI::Widgets::Selection::ComboBox>(m_metadata->Get<int>(kVerticalWrap));
	verticalWrap.choices = wrapModes;
	verticalWrap.ValueChangedEvent += [this, kVerticalWrap](int p_choice) {
		m_metadata->Set(kVerticalWrap, p_choice);
	};

	WpCore::Helpers::GUIDrawer::DrawBoolean(*m_settingsColumns, kEnableMipmapping,
		[this, kEnableMipmapping]() {
			return m_metadata->Get<bool>(kEnableMipmapping);
		},
		[this, kEnableMipmapping](bool value) {
			m_metadata->Set<bool>(kEnableMipmapping, value);
		}
	);
}

void WpEditor::Panels::AssetProperties::Apply()
{
	m_metadata->Rewrite();

	const auto resourcePath = EDITOR_EXEC(GetResourcePath(m_resource));
	const auto fileType = WpTools::Utils::PathParser::GetFileType(m_resource);

	if (fileType == WpTools::Utils::PathParser::EFileType::MODEL)
	{
		auto& modelManager = WPSERVICE(WpCore::ResourceManagement::ModelManager);
		if (modelManager.IsResourceRegistered(resourcePath))
		{
			modelManager.AResourceManager::ReloadResource(resourcePath);
			EDITOR_PANEL(WpEditor::Panels::Inspector, "Inspector").Refresh();
			EDITOR_PANEL(WpEditor::Panels::MaterialEditor, "Material Editor").Refresh();
		}
	}
	else if (fileType == WpTools::Utils::PathParser::EFileType::TEXTURE)
	{
		auto& textureManager = WPSERVICE(WpCore::ResourceManagement::TextureManager);
		if (textureManager.IsResourceRegistered(resourcePath))
		{
			textureManager.AResourceManager::ReloadResource(resourcePath);
		}
	}

	Refresh();
}
