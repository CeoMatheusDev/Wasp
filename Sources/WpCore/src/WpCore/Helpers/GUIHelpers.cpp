/**
 * @project: WaspEngine
 * @author: WaspEngine Tech.
 * @licence: MIT
 */

#include <WpRendering/Resources/Texture.h>

#include "WpCore/Helpers/GUIHelpers.h"

namespace
{
	WpRendering::Resources::Texture* __EMPTY_TEXTURE = nullptr;
	WpCore::Helpers::GUIHelpers::FileItemBuilderCallback __FILE_ITEM_BUILDER;
	WpCore::Helpers::GUIHelpers::PickerProviderCallback __PICKER_PROVIDER;
	WpCore::Helpers::GUIHelpers::PickerSearchTextProviderCallback __PICKER_SEARCH_TEXT_PROVIDER;
	WpCore::Helpers::GUIHelpers::IconProviderCallback __ICON_PROVIDER;
	WpCore::Helpers::GUIHelpers::OpenProviderCallback __OPEN_PROVIDER;
	WpCore::Helpers::GUIHelpers::ActorSelectionProviderCallback __ACTOR_SELECTION_PROVIDER;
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

void WpCore::Helpers::GUIHelpers::ProvideEmptyTexture(WpRendering::Resources::Texture& p_emptyTexture)
{
	__EMPTY_TEXTURE = &p_emptyTexture;
}

WpRendering::Resources::Texture* WpCore::Helpers::GUIHelpers::GetEmptyTexture()
{
	return __EMPTY_TEXTURE;
}

void WpCore::Helpers::GUIHelpers::SetFileItemBuilder(FileItemBuilderCallback p_builder)
{
	__FILE_ITEM_BUILDER = std::move(p_builder);
}

void WpCore::Helpers::GUIHelpers::OpenAssetPicker(
	WpTools::Utils::PathParser::EFileType p_fileType,
	std::function<void(std::string)> p_onSelect,
	bool p_searchProjectFiles,
	bool p_searchEngineFiles
)
{
	if (!__FILE_ITEM_BUILDER || !__PICKER_PROVIDER)
		return;

	auto assetItems = __FILE_ITEM_BUILDER(p_fileType, p_onSelect, p_searchProjectFiles, p_searchEngineFiles);

	PickerItemList items;
	items.Add({ "__none__", "None", "Clear the current selection", 0, [p_onSelect] { p_onSelect(""); } });
	for (const auto& item : assetItems.Items())
		items.Add(item);

	__PICKER_PROVIDER(std::move(items), TitleFromFileType(p_fileType));
}

void WpCore::Helpers::GUIHelpers::SetOpenProvider(OpenProviderCallback p_provider)
{
	__OPEN_PROVIDER = std::move(p_provider);
}

void WpCore::Helpers::GUIHelpers::Open(const std::string& p_path)
{
	if (__OPEN_PROVIDER && !p_path.empty())
		__OPEN_PROVIDER(p_path);
}

void WpCore::Helpers::GUIHelpers::SetIconProvider(IconProviderCallback p_provider)
{
	__ICON_PROVIDER = std::move(p_provider);
}

uint32_t WpCore::Helpers::GUIHelpers::GetIconForFileType(WpTools::Utils::PathParser::EFileType p_fileType)
{
	return __ICON_PROVIDER ? __ICON_PROVIDER(p_fileType) : 0;
}

void WpCore::Helpers::GUIHelpers::SetPickerProvider(PickerProviderCallback p_provider)
{
	__PICKER_PROVIDER = std::move(p_provider);
}

void WpCore::Helpers::GUIHelpers::OpenPicker(PickerItemList p_items, std::string p_title)
{
	if (__PICKER_PROVIDER)
		__PICKER_PROVIDER(std::move(p_items), std::move(p_title));
}

void WpCore::Helpers::GUIHelpers::SetPickerSearchTextProvider(PickerSearchTextProviderCallback p_provider)
{
	__PICKER_SEARCH_TEXT_PROVIDER = std::move(p_provider);
}

std::string WpCore::Helpers::GUIHelpers::GetPickerSearchText()
{
	return __PICKER_SEARCH_TEXT_PROVIDER ? __PICKER_SEARCH_TEXT_PROVIDER() : "";
}

void WpCore::Helpers::GUIHelpers::SetActorIconID(uint32_t p_id)
{
	__ACTOR_ICON_ID = p_id;
}

uint32_t WpCore::Helpers::GUIHelpers::GetActorIconID()
{
	return __ACTOR_ICON_ID;
}

void WpCore::Helpers::GUIHelpers::SetActorSelectionProvider(ActorSelectionProviderCallback p_provider)
{
	__ACTOR_SELECTION_PROVIDER = std::move(p_provider);
}

void WpCore::Helpers::GUIHelpers::SelectActor(uint64_t p_guid)
{
	if (__ACTOR_SELECTION_PROVIDER)
		__ACTOR_SELECTION_PROVIDER(p_guid);
}

void WpCore::Helpers::GUIHelpers::SetAssetExistsChecker(AssetExistsCallback p_checker)
{
	__ASSET_EXISTS_CHECKER = std::move(p_checker);
}

bool WpCore::Helpers::GUIHelpers::AssetExists(const std::string& p_path)
{
	return __ASSET_EXISTS_CHECKER && __ASSET_EXISTS_CHECKER(p_path);
}
