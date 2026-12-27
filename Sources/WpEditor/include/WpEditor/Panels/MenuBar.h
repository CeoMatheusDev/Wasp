/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpUI/Panels/PanelMenuBar.h>
#include <WpUI/Panels/PanelWindow.h>
#include <WpUI/Widgets/Menu/MenuItem.h>

namespace WpEditor::Panels
{
	class MenuBar : public WpUI::Panels::PanelMenuBar
	{
		using PanelMap = std::unordered_map<std::string, std::pair<std::reference_wrapper<WpUI::Panels::PanelWindow>, std::reference_wrapper<WpUI::Widgets::Menu::MenuItem>>>;

	public:
		/**
		* Constructor
		*/
		MenuBar();
		
		/**
		* Check inputs for menubar shortcuts
		* @param p_deltaTime
		*/
		void HandleShortcuts(float p_deltaTime);

		/**
		* Register a panel to the menu bar window menu
		*/
		void RegisterPanel(const std::string& p_name, WpUI::Panels::PanelWindow& p_panel);

		/**
		* @note This needs to be called after all other panels have been intialized, as the content of other
		* panels is required to initialize some settings
		*/
		void InitializeSettingsMenu();

	private:
		void CreateFileMenu();
		void CreateBuildMenu();
		void CreateWindowMenu();
		void CreateActorsMenu();
		void CreateResourcesMenu();
		void CreateToolsMenu();
		void CreatePluginsMenu();
		void CreateSettingsMenu();
		void CreateLayoutMenu();
		void CreateHelpMenu();

		void UpdateToggleableItems();
		void OpenEveryWindows(bool p_state);

	private:
		PanelMap m_panels;
		WpUI::Widgets::Menu::MenuList* m_settingsMenu = nullptr;
		WpUI::Widgets::Menu::MenuList* m_windowMenu = nullptr;
	};
}
