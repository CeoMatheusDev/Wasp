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
	const std::filesystem::path kPipelineCacheFilePath = kEditorDataPath / "Cache" / "pipeline_cache.bin";

	/**
	* Returns the folder scanned for plugin libraries (Next to the executable, so a plugin build can
	* drop its library there without touching the engine installation)
	*/
	inline std::filesystem::path GetPluginsFolderPath()
	{
		const std::filesystem::path executablePath = WpTools::Utils::SystemCalls::GetExecutablePath();

		if (executablePath.empty())
		{
			return std::filesystem::path{ "Plugins" };
		}

		return executablePath.parent_path() / "Plugins";
	}
}
