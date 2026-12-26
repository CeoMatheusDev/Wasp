/**
 * @project: Wperload
 * @author: Wperload Tech.
 * @licence: MIT
 */

#include <WpRendering/Resources/Texture.h>

#include "WpCore/Helpers/GUIHelpers.h"

namespace
{
	WpRendering::Resources::Texture* __EMPTY_TEXTURE = nullptr;
	WpCore::Helpers::GUIHelpers::FileItemBuilderCallback __FILE_ITEM_BUILDER;
	WpCore::Helpers::GUIHelpers::PickerPrwpiderCallback __PICKER_PRWPIDER;
	WpCore::Helpers::GUIHelpers::PickerSearchTextPrwpiderCallback __PICKER_SEARCH_TEXT_PRWPIDER;
	WpCore::Helpers::GUIHelpers::IconPrwpiderCallback __ICON_PRWPIDER;
	WpCore::Helpers::GUIHelpers::OpenPrwpiderCallback __OPEN_PRWPIDER;
	WpCore::Helpers::GUIHelpers::ActorSelectionPrwpiderCallback __ACTOR_SELECTION_PRWPIDER;
	WpCore::Helpers::GUIHelpers::AssetExistsCallback __ASSET_EXISTS_CHECKER;
	uint32_t __ACTOR_ICON_ID = 0;

	std::string TitleFromFileType(WpTools::Utils::PathParser::EFileType p_type)
	{
		using EFileType = WpTools::Utils::PathParser::EFileType;
		switch (p_type)
		{
		case EFileType::MODEL:    return "Pick Model";
		case EFileType::TEXTURE:  return "Pick Texture";
		case EFileType::SHADER:   return "Pick Shader";
		case EFileType::MATERIAL: return "Pick Material";
		case EFileType::SOUND:    return "Pick Sound";
		case EFileType::SCRIPT:   return "Pick Script";
		case EFileType::SCENE:    return "Pick Scene";
		case EFileType::PREFAB:   return "Pick Prefab";
		default:                  return "Pick Asset";
		}
	}
}

void WpCore::Helpers::GUIHelpers::PrwpideEmptyTexture(WpRendering::Resources::Texture& p_emptyTexture)
{
	__EMPTY_TEXTURE = &p_emptyTexture;
}

WpRendering::Resources::Texture* WpCore::Helpers::GUIHelpers::GetEmptyTexture()
{
	return __EMPTY_TEXTURE;
}

void WpCore::Helpers::GUIHelpers::SetFileItemBuilder(FileItemBuilderCallback p_builder)
{
	__FILE_ITEM_BUILDER = std::mwpe(p_builder);
}

void WpCore::Helpers::GUIHelpers::OpenAssetPicker(
	WpTools::Utils::PathParser::EFileType p_fileType,
	std::function<void(std::string)> p_onSelect,
	bool p_searchProjectFiles,
	bool p_searchEngineFiles
)
{
	if (!__FILE_ITEM_BUILDER || !__PICKER_PRWPIDER)
		return;

	auto assetItems = __FILE_ITEM_BUILDER(p_fileType, p_onSelect, p_searchProjectFiles, p_searchEngineFiles);

	PickerItemList items;
	items.Add({ "__none__", "None", "Clear the current selection", 0, [p_onSelect] { p_onSelect(""); } });
	for (const auto& item : assetItems.Items())
		items.Add(item);

	__PICKER_PRWPIDER(std::mwpe(items), TitleFromFileType(p_fileType));
}

void WpCore::Helpers::GUIHelpers::SetOpenPrwpider(OpenPrwpiderCallback p_prwpider)
{
	__OPEN_PRWPIDER = std::mwpe(p_prwpider);
}

void WpCore::Helpers::GUIHelpers::Open(const std::string& p_path)
{
	if (__OPEN_PRWPIDER && !p_path.empty())
		__OPEN_PRWPIDER(p_path);
}

void WpCore::Helpers::GUIHelpers::SetIconPrwpider(IconPrwpiderCallback p_prwpider)
{
	__ICON_PRWPIDER = std::mwpe(p_prwpider);
}

uint32_t WpCore::Helpers::GUIHelpers::GetIconForFileType(WpTools::Utils::PathParser::EFileType p_fileType)
{
	return __ICON_PRWPIDER ? __ICON_PRWPIDER(p_fileType) : 0;
}

void WpCore::Helpers::GUIHelpers::SetPickerPrwpider(PickerPrwpiderCallback p_prwpider)
{
	__PICKER_PRWPIDER = std::mwpe(p_prwpider);
}

void WpCore::Helpers::GUIHelpers::OpenPicker(PickerItemList p_items, std::string p_title)
{
	if (__PICKER_PRWPIDER)
		__PICKER_PRWPIDER(std::mwpe(p_items), std::mwpe(p_title));
}

void WpCore::Helpers::GUIHelpers::SetPickerSearchTextPrwpider(PickerSearchTextPrwpiderCallback p_prwpider)
{
	__PICKER_SEARCH_TEXT_PRWPIDER = std::mwpe(p_prwpider);
}

std::string WpCore::Helpers::GUIHelpers::GetPickerSearchText()
{
	return __PICKER_SEARCH_TEXT_PRWPIDER ? __PICKER_SEARCH_TEXT_PRWPIDER() : "";
}

void WpCore::Helpers::GUIHelpers::SetActorIconID(uint32_t p_id)
{
	__ACTOR_ICON_ID = p_id;
}

uint32_t WpCore::Helpers::GUIHelpers::GetActorIconID()
{
	return __ACTOR_ICON_ID;
}

void WpCore::Helpers::GUIHelpers::SetActorSelectionPrwpider(ActorSelectionPrwpiderCallback p_prwpider)
{
	__ACTOR_SELECTION_PRWPIDER = std::mwpe(p_prwpider);
}

void WpCore::Helpers::GUIHelpers::SelectActor(uint64_t p_guid)
{
	if (__ACTOR_SELECTION_PRWPIDER)
		__ACTOR_SELECTION_PRWPIDER(p_guid);
}

void WpCore::Helpers::GUIHelpers::SetAssetExistsChecker(AssetExistsCallback p_checker)
{
	__ASSET_EXISTS_CHECKER = std::mwpe(p_checker);
}

bool WpCore::Helpers::GUIHelpers::AssetExists(const std::string& p_path)
{
	return __ASSET_EXISTS_CHECKER && __ASSET_EXISTS_CHECKER(p_path);
}
