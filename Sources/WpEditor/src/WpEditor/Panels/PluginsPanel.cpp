/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

#include <WpDebug/Logger.h>

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Plugins/PluginManager.h>

#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/Visual/Separator.h>

#include <WpEditor/Panels/PluginsPanel.h>
#include <WpEditor/Settings/EditorSettings.h>
#include <WpEditor/Utils/FileSystem.h>

using namespace WpUI::Panels;
using namespace WpUI::Widgets;

WpEditor::Panels::PluginsPanel::PluginsPanel
(
	const std::string& p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings
) :
	PanelWindow(p_title, p_opened, p_windowSettings),
	m_toolbar(CreateWidget<Layout::Group>()),
	m_folderText(CreateWidget<Texts::Text>()),
	m_pluginsEnabledCheckBox(CreateWidget<Selection::CheckBox>(true, "Enable plugins")),
	m_pluginsGroup(CreateWidget<Layout::Group>())
{
	m_toolbar.horizontal = true;

	m_toolbar.CreateWidget<Buttons::Button>("Rescan plugins folder").ClickedEvent += [this]
	{
		QueueAction([this]
		{
			if (auto* manager = GetManager())
			{
				manager->Discover();
			}
		});
	};

	m_toolbar.CreateWidget<Buttons::Button>("Open plugins folder").ClickedEvent += [this]
	{
		QueueAction([]
		{
			const auto folder = WpEditor::Utils::FileSystem::GetPluginsFolderPath();

			std::error_code folderError;
			std::filesystem::create_directories(folder, folderError);

			WpTools::Utils::SystemCalls::ShowInExplorer(folder.string());
		});
	};

	m_pluginsEnabledCheckBox.ValueChangedEvent += [this](bool p_value)
	{
		QueueAction([this, p_value]
		{
			Settings::EditorSettings::PluginsEnabled = p_value;

			auto* manager = GetManager();

			if (!manager)
			{
				WPLOG_WARNING("Cannot apply the plugin option: the plugin manager is not available");
				return;
			}

			if (p_value)
			{
				manager->Discover();

				for (const auto& name : Settings::EditorSettings::GetEnabledPluginNames())
				{
					manager->Load(name);
				}
			}
			else
			{
				manager->UnloadAll();
			}
		});
	};
}

void WpEditor::Panels::PluginsPanel::RefreshIfNeeded()
{
	if (!m_queuedActions.empty())
	{
		auto actions = std::move(m_queuedActions);
		m_queuedActions.clear();

		for (const auto& action : actions)
		{
			if (action)
			{
				action();
			}
		}

		m_dirty = true;
	}

	const std::string signature = BuildSignature();

	if (!m_dirty && signature == m_lastSignature)
	{
		return;
	}

	m_dirty = false;
	m_lastSignature = signature;

	RebuildContent();
}

void WpEditor::Panels::PluginsPanel::Refresh()
{
	m_dirty = true;
	RefreshIfNeeded();
}

WpCore::Plugins::PluginManager* WpEditor::Panels::PluginsPanel::GetManager() const
{
	return WpCore::Global::ServiceLocator::TryGet<WpCore::Plugins::PluginManager>();
}

void WpEditor::Panels::PluginsPanel::RebuildContent()
{
	m_pluginsGroup.RemoveAllWidgets();

	auto* manager = GetManager();

	if (!manager)
	{
		m_folderText.content = "No plugin folder: the plugin manager is not available.";
		m_pluginsGroup.CreateWidget<Texts::Text>(
			"The plugin manager is not available. It is created by the editor at startup."
		);
		return;
	}

	m_folderText.content = "Folder: " + manager->GetPluginDirectory().string();
	m_pluginsEnabledCheckBox.value = Settings::EditorSettings::PluginsEnabled.Get();

	const auto plugins = manager->GetPlugins();

	if (plugins.empty())
	{
		m_pluginsGroup.CreateWidget<Texts::Text>(
			"No plugin found. Put a plugin library in the folder above, then press \"Rescan plugins folder\"."
		);
		return;
	}

	for (const auto& plugin : plugins)
	{
		const std::string name = plugin.info.name;
		const bool loaded = plugin.state == WpCore::Plugins::EPluginState::LOADED;

		auto& entry = m_pluginsGroup.CreateWidget<Layout::Group>();
		entry.CreateWidget<Visual::Separator>();

		entry.CreateWidget<Texts::Text>(
			name + "  v" + (plugin.info.version.empty() ? std::string{ "?" } : plugin.info.version) +
			"  [" + WpCore::Plugins::GetPluginStateName(plugin.state) + "]"
		);

		if (!plugin.info.author.empty())
		{
			entry.CreateWidget<Texts::Text>("Author: " + plugin.info.author);
		}

		if (!plugin.info.description.empty())
		{
			entry.CreateWidget<Texts::Text>(plugin.info.description);
		}

		entry.CreateWidget<Texts::Text>("Library: " + plugin.info.path.filename().string());

		if (!plugin.error.empty())
		{
			entry.CreateWidget<Texts::Text>("Error: " + plugin.error);
		}

		auto& buttons = entry.CreateWidget<Layout::Group>();
		buttons.horizontal = true;

		CreateActionButton(buttons, "Load", loaded, [this, name]
		{
			if (auto* pluginManager = GetManager())
			{
				pluginManager->Load(name);
			}
		});

		CreateActionButton(buttons, "Unload", !loaded, [this, name]
		{
			if (auto* pluginManager = GetManager())
			{
				pluginManager->Unload(name);
			}
		});

		CreateActionButton(buttons, "Reload", !loaded, [this, name]
		{
			if (auto* pluginManager = GetManager())
			{
				pluginManager->Reload(name);
			}
		});

		auto& startupCheckBox = entry.CreateWidget<Selection::CheckBox>(
			Settings::EditorSettings::IsPluginEnabledOnStartup(name),
			"Load on startup"
		);

		startupCheckBox.ValueChangedEvent += [name](bool p_value)
		{
			Settings::EditorSettings::SetPluginEnabledOnStartup(name, p_value);
		};
	}
}

std::string WpEditor::Panels::PluginsPanel::BuildSignature() const
{
	auto* manager = GetManager();

	if (!manager)
	{
		return "no-manager";
	}

	std::string signature = manager->GetPluginDirectory().string();
	signature += Settings::EditorSettings::PluginsEnabled.Get() ? "|enabled" : "|disabled";

	for (const auto& plugin : manager->GetPlugins())
	{
		signature += ";" + plugin.info.name;
		signature += ":" + std::to_string(static_cast<int>(plugin.state));
		signature += ":" + plugin.error;
		signature += Settings::EditorSettings::IsPluginEnabledOnStartup(plugin.info.name) ? ":startup" : "";
	}

	return signature;
}

void WpEditor::Panels::PluginsPanel::QueueAction(std::function<void()> p_action)
{
	m_queuedActions.push_back(std::move(p_action));
}

WpUI::Widgets::Buttons::Button& WpEditor::Panels::PluginsPanel::CreateActionButton(
	WpUI::Internal::WidgetContainer& p_container,
	const std::string& p_label,
	bool p_disabled,
	std::function<void()> p_action
)
{
	auto& button = p_container.CreateWidget<Buttons::Button>(p_label, WpMaths::FVector2(0.0f, 0.0f), p_disabled);

	button.ClickedEvent += [this, p_action = std::move(p_action)]
	{
		/* Plugin code must not run while widgets are being drawn */
		QueueAction(p_action);
	};

	return button;
}
