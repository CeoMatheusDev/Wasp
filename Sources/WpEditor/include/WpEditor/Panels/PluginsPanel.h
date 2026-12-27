/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <functional>
#include <string>
#include <vector>

#include <WpUI/Panels/PanelWindow.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Selection/CheckBox.h>
#include <WpUI/Widgets/Texts/Text.h>

namespace WpCore::Plugins
{
	class PluginManager;
}

namespace WpUI::Internal
{
	class WidgetContainer;
}

namespace WpUI::Widgets::Buttons
{
	class Button;
}

namespace WpEditor::Panels
{
	/**
	* Lists every plugin of the plugin folder and lets the user load, unload, reload and enable
	* them. The state of the plugins that must be loaded on startup is persisted in the editor
	* settings, so the panel is also the "plugin option" of the editor.
	*
	* Plugin code never runs while the widgets are being drawn: every button only queues an action,
	* which is executed by RefreshIfNeeded (called by the editor once per frame, outside of the
	* drawing phase).
	*/
	class PluginsPanel : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		PluginsPanel
		(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Execute the queued actions and rebuild the plugin list when something changed
		* @note Must be called outside of the widget drawing phase
		*/
		void RefreshIfNeeded();

		/**
		* Rebuild the plugin list now
		*/
		void Refresh();

	private:
		/**
		* Returns the plugin manager of the editor (nullptr when plugins are not available)
		*/
		WpCore::Plugins::PluginManager* GetManager() const;

		/**
		* Rebuild every widget of the panel from the current plugin state
		*/
		void RebuildContent();

		/**
		* Returns a string identifying the current plugin state (Used to detect changes)
		*/
		std::string BuildSignature() const;

		/**
		* Queue an action to be executed by the next RefreshIfNeeded call
		* @param p_action
		*/
		void QueueAction(std::function<void()> p_action);

		/**
		* Create a button whose click queues an action
		* @param p_container
		* @param p_label
		* @param p_disabled
		* @param p_action
		*/
		WpUI::Widgets::Buttons::Button& CreateActionButton
		(
			WpUI::Internal::WidgetContainer& p_container,
			const std::string& p_label,
			bool p_disabled,
			std::function<void()> p_action
		);

	private:
		WpUI::Widgets::Layout::Group& m_toolbar;
		WpUI::Widgets::Texts::Text& m_folderText;
		WpUI::Widgets::Selection::CheckBox& m_pluginsEnabledCheckBox;
		WpUI::Widgets::Layout::Group& m_pluginsGroup;

		std::vector<std::function<void()>> m_queuedActions;
		std::string m_lastSignature;
		bool m_dirty = true;
	};
}
