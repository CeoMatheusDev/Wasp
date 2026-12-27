/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Resources/Shader.h>
#include <WpUI/Panels/PanelWindow.h>
#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Widgets/InputFields/AssetField.h>
#include <WpUI/Widgets/Buttons/AButton.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Layout/Columns.h>

namespace WpCore::Resources { class Material; }

namespace WpEditor::Panels
{
	class MaterialEditor : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		MaterialEditor
		(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Refresh the material editor
		*/
		void Refresh();

		/**
		* Defines the target material of the material editor
		* @param p_newTarget
		*/
		void SetTarget(WpCore::Resources::Material& p_newTarget);

		/**
		* Returns the target of the material editor
		*/
		WpCore::Resources::Material* GetTarget() const;

		/**
		* Remove the target of the material editor (Clear the material editor)
		*/
		void RemoveTarget();

		/**
		* Launch the preview of the currently targeted material
		*/
		void Preview();

		/**
		* Reset material
		*/
		void Reset();
		
	private:
		void OnMaterialDropped();
		void OnShaderDropped();

		void CreateHeaderButtons();
		void CreateMaterialSelector();
		void CreateShaderSelector();
		void CreateMaterialSettings();
		void CreateMaterialFeatures();
		void CreateMaterialProperties();

		void GenerateMaterialSettingsContent();
		void GenerateMaterialFeaturesContent();
		void GenerateMaterialPropertiesContent();

	private:
		WpCore::Resources::Material* m_target = nullptr;
		WpRendering::Resources::Shader* m_shader = nullptr;

		WpUI::Widgets::InputFields::AssetField* m_targetMaterialText = nullptr;
		WpUI::Widgets::InputFields::AssetField* m_shaderText = nullptr;

		WpUI::Widgets::Buttons::AButton* m_editShaderButton = nullptr;
		WpUI::Widgets::Buttons::AButton* m_compileShaderButton = nullptr;

		WpTools::Eventing::Event<> m_materialDroppedEvent;
		WpTools::Eventing::Event<> m_shaderDroppedEvent;

		WpUI::Widgets::Layout::Group* m_settings = nullptr;
		WpUI::Widgets::Layout::Group* m_materialPipelineState = nullptr;
		WpUI::Widgets::Layout::Group* m_materialSettings = nullptr;
		WpUI::Widgets::Layout::Group* m_materialFeatures = nullptr;
		WpUI::Widgets::Layout::Group* m_materialProperties = nullptr;

		WpUI::Widgets::Layout::Columns<2>* m_materialPipelineStateColumns = nullptr;
		WpUI::Widgets::Layout::Columns<2>* m_materialSettingsColumns = nullptr;
		WpUI::Widgets::Layout::Columns<2>* m_materialFeaturesColumns = nullptr;
		WpUI::Widgets::Layout::Columns<2>* m_materialPropertiesColumns = nullptr;
	};
}