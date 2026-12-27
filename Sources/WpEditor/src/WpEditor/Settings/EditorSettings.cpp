/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include <WpEditor/Settings/EditorSettings.h>
#include <WpTools/Filesystem/IniFile.h>
#include <WpTools/Utils/SystemCalls.h>

template<class T>
void LoadIniEntry(WpTools::Filesystem::IniFile& iniFile, const std::string& entry, WpEditor::Settings::EditorSettings::Property<T>& out)
{
	if (iniFile.IsKeyExisting(entry))
	{
		out = iniFile.Get<T>(entry);
	}
}

namespace
{
	constexpr char kPluginNameSeparator = ';';

	/**
	* Remove the spaces surrounding a string
	* @param p_value
	*/
	std::string TrimPluginName(const std::string& p_value)
	{
		const auto first = p_value.find_first_not_of(" \t");

		if (first == std::string::npos)
		{
			return {};
		}

		const auto last = p_value.find_last_not_of(" \t");

		return p_value.substr(first, last - first + 1);
	}

	/**
	* Split the "enabled plugins" setting into plugin names
	* @param p_value
	*/
	std::vector<std::string> SplitPluginNames(const std::string& p_value)
	{
		std::vector<std::string> names;
		std::string current;

		for (const char character : p_value)
		{
			if (character == kPluginNameSeparator)
			{
				const std::string name = TrimPluginName(current);

				if (!name.empty())
				{
					names.push_back(name);
				}

				current.clear();
				continue;
			}

			current += character;
		}

		const std::string name = TrimPluginName(current);

		if (!name.empty())
		{
			names.push_back(name);
		}

		return names;
	}
}

std::vector<std::string> WpEditor::Settings::EditorSettings::GetEnabledPluginNames()
{
	return SplitPluginNames(EnabledPlugins.Get());
}

void WpEditor::Settings::EditorSettings::SetEnabledPluginNames(const std::vector<std::string>& p_names)
{
	std::string value;

	for (const auto& name : p_names)
	{
		const std::string trimmedName = TrimPluginName(name);

		if (trimmedName.empty())
		{
			continue;
		}

		if (!value.empty())
		{
			value += kPluginNameSeparator;
		}

		value += trimmedName;
	}

	EnabledPlugins = value;
}

bool WpEditor::Settings::EditorSettings::IsPluginEnabledOnStartup(const std::string& p_name)
{
	const auto names = GetEnabledPluginNames();

	return std::find(names.begin(), names.end(), p_name) != names.end();
}

void WpEditor::Settings::EditorSettings::SetPluginEnabledOnStartup(const std::string& p_name, bool p_enabled)
{
	if (p_name.empty())
	{
		return;
	}

	auto names = GetEnabledPluginNames();
	const auto found = std::find(names.begin(), names.end(), p_name);

	if (p_enabled && found == names.end())
	{
		names.push_back(p_name);
	}
	else if (!p_enabled && found != names.end())
	{
		names.erase(found);
	}

	SetEnabledPluginNames(names);
}

WpTools::Filesystem::IniFile GetEditorIniFile()
{
	const auto filePath = std::filesystem::path{ WpTools::Utils::SystemCalls::GetPathToAppdata() } /
		"WaspEngine" /
		"Wasp" /
		"editor.ini";

	return WpTools::Filesystem::IniFile{ filePath.string() };
}

void WpEditor::Settings::EditorSettings::Save()
{
	WpTools::Filesystem::IniFile iniFile = GetEditorIniFile();

	iniFile.RemoveAll();
	iniFile.Add("show_geometry_bounds", ShowGeometryBounds.Get());
	iniFile.Add("show_light_bounds", ShowLightBounds.Get());
	iniFile.Add("editor_frustum_geometry_culling", EditorFrustumGeometryCulling.Get());
	iniFile.Add("editor_frustum_light_culling", EditorFrustumLightCulling.Get());
	iniFile.Add("light_billboard_scale", LightBillboardScale.Get());
	iniFile.Add("reflection_probe_scale", ReflectionProbeScale.Get());
	iniFile.Add("translation_snap_unit", TranslationSnapUnit.Get());
	iniFile.Add("rotation_snap_unit", RotationSnapUnit.Get());
	iniFile.Add("scaling_snap_unit", ScalingSnapUnit.Get());
	iniFile.Add("color_theme", ColorTheme.Get());
	iniFile.Add("ui_scale", UIScale.Get());
	iniFile.Add("beta_dpi_awareness_dialog_presented", BetaDpiAwarenessDialogPresented.Get());
	iniFile.Add("console_max_logs", ConsoleMaxLogs.Get());
	iniFile.Add("code_editor_command", CodeEditorCommand.Get());
	iniFile.Add("always_regenerate_scripting_symbols", RegenerateScriptingProjectFilesOnStartup.Get());
	iniFile.Add("plugins_enabled", PluginsEnabled.Get());
	iniFile.Add("enabled_plugins", EnabledPlugins.Get());
	iniFile.Rewrite();
}

void WpEditor::Settings::EditorSettings::Load()
{
	WpTools::Filesystem::IniFile iniFile = GetEditorIniFile();

	LoadIniEntry<bool>(iniFile, "show_geometry_bounds", ShowGeometryBounds);
	LoadIniEntry<bool>(iniFile, "show_light_bounds", ShowLightBounds);
	LoadIniEntry<bool>(iniFile, "show_geometry_frustum_culling_in_scene_view", EditorFrustumGeometryCulling);
	LoadIniEntry<bool>(iniFile, "show_light_frustum_culling_in_scene_view", EditorFrustumLightCulling);
	LoadIniEntry<float>(iniFile, "light_billboard_scale", LightBillboardScale);
	LoadIniEntry<float>(iniFile, "reflection_probe_scale", ReflectionProbeScale);
	LoadIniEntry<float>(iniFile, "translation_snap_unit", TranslationSnapUnit);
	LoadIniEntry<float>(iniFile, "rotation_snap_unit", RotationSnapUnit);
	LoadIniEntry<float>(iniFile, "scaling_snap_unit", ScalingSnapUnit);
	LoadIniEntry<int>(iniFile, "color_theme", ColorTheme);
	LoadIniEntry<int>(iniFile, "ui_scale", UIScale);
	LoadIniEntry<bool>(iniFile, "beta_dpi_awareness_dialog_presented", BetaDpiAwarenessDialogPresented);
	LoadIniEntry<int>(iniFile, "console_max_logs", ConsoleMaxLogs);
	LoadIniEntry<std::string>(iniFile, "code_editor_command", CodeEditorCommand);
	LoadIniEntry<bool>(iniFile, "always_regenerate_scripting_symbols", RegenerateScriptingProjectFilesOnStartup);
	LoadIniEntry<bool>(iniFile, "plugins_enabled", PluginsEnabled);
	LoadIniEntry<std::string>(iniFile, "enabled_plugins", EnabledPlugins);
}
