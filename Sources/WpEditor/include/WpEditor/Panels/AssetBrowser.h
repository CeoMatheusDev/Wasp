/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <filesystem>
#include <queue>
#include <unordered_map>

#include <WpRendering/Resources/Loaders/TextureLoader.h>
#include <WpUI/Panels/PanelWindow.h>
#include <WpUI/Widgets/Layout/TreeNode.h>
#include <WpUI/Widgets/Layout/Group.h>

namespace WpEditor::Panels
{
	/**
	* A panel that handle asset management
	*/
	class AssetBrowser : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @parma p_opened
		* @param p_windowSettings
		*/
		AssetBrowser(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Fill the asset browser panels with widgets corresponding to elements in the asset folder
		*/
		void Fill();

		/**
		* Clear the asset browser widgets
		*/
		void Clear();

		/**
		* Refresh the asset browser widgets (Clear + Fill)
		*/
		void Refresh();

	private:
		void ParseFolder(WpUI::Widgets::Layout::TreeNode& p_root, const std::filesystem::directory_entry& p_directory, bool p_isEngineItem);
		void ConsiderItem(WpUI::Widgets::Layout::TreeNode* p_root, const std::filesystem::directory_entry& p_entry, bool p_isEngineItem, bool p_autoOpen = false);

	private:
		WpUI::Widgets::Layout::Group* m_assetList;
		std::unordered_map<WpUI::Widgets::Layout::TreeNode*, std::filesystem::path> m_pathUpdate;
	};
}