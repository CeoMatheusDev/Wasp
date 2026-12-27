#pragma once
/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <filesystem>

#include <WpTools/Utils/SystemCalls.h>

namespace WpEditor::Utils::FileSystem
{
	const std::filesystem::path kAppdataPath = WpTools::Utils::SystemCalls::GetPathToAppdata();
	const std::filesystem::path kEditorDataPath = kAppdataPath / "WaspEngine" / "Wasp";
	const std::filesystem::path kLayoutFilePath = kEditorDataPath / "layout.ini";
	const std::filesystem::path kLayoutsFolderPath = kEditorDataPath / "Layouts";
	const std::filesystem::path kSettingsFilePath = kEditorDataPath / "settings.ini";
	const std::filesystem::path kProjectRegistryFilePath = kEditorDataPath / "projects.ini";
}
