/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <variant>

#include <WpTools/Filesystem/IniFile.h>
#include <WpTools/Eventing/Event.h>

#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Panels/PanelWindow.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/InputFields/AssetField.h>
#include <WpUI/Widgets/Layout/Columns.h>
#include <WpUI/Widgets/Buttons/Button.h>

#include <WpRendering/Resources/Model.h>
#include <WpRendering/Resources/Texture.h>

namespace WpEditor::Panels
{
	class AssetProperties : public WpUI::Panels::PanelWindow
	{
	public:
		using EditableAssets = std::variant<WpRendering::Resources::Model*, WpRendering::Resources::Texture*>;

		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		AssetProperties(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Defines the target of the asset settings editor
		* @param p_path
		*/
		void SetTarget(const std::string& p_path);

        /**
        * Refresh the panel to show the current target settings
        */
        void Refresh();

		/**
		* Launch the preview of the target asset
		*/
		void Preview();

	private:
		void CreateHeaderButtons();
        void CreateAssetSelector();
		void CreateSettings();
		void CreateInfo();
		void CreateModelSettings();
		void CreateTextureSettings();
		void Apply();

	private:
		std::string m_resource;

        WpTools::Eventing::Event<> m_targetChanged;
        WpUI::Widgets::Layout::Group* m_settings = nullptr;
        WpUI::Widgets::Layout::Group* m_info = nullptr;
        WpUI::Widgets::Buttons::Button* m_applyButton = nullptr;
        WpUI::Widgets::Buttons::Button* m_revertButton = nullptr;
        WpUI::Widgets::Buttons::Button* m_previewButton = nullptr;
        WpUI::Widgets::Buttons::Button* m_resetButton = nullptr;
        WpUI::Widgets::AWidget* m_headerSeparator = nullptr;
        WpUI::Widgets::AWidget* m_headerLineBreak = nullptr;
		WpUI::Widgets::Layout::Columns<2>* m_settingsColumns = nullptr;
		WpUI::Widgets::Layout::Columns<2>* m_infoColumns = nullptr;
        WpUI::Widgets::InputFields::AssetField* m_assetSelector = nullptr;
		std::unique_ptr<WpTools::Filesystem::IniFile> m_metadata;
	};
}