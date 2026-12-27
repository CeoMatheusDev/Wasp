/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Graphics/Texture.h>
#include <WpTools/Utils/OptRef.h>
#include <WpUI/Widgets/Visual/Image.h>
#include <WpUI/Widgets/Selection/ComboBox.h>
#include <WpUI/Panels/PanelWindow.h>

namespace WpEditor::Panels
{
	enum class EScaleMode : uint8_t
	{
		ONE_TO_ONE,
		PERCENTAGE_5,
		PERCENTAGE_10,
		PERCENTAGE_25,
		PERCENTAGE_50,
		PERCENTAGE_100,
		PERCENTAGE_200,
		PERCENTAGE_400,
		PERCENTAGE_800
	};

	class TextureDebugger : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Creates a texture debugger.
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		TextureDebugger(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Destroys the texture debugger.
		*/
		virtual ~TextureDebugger();

		/**
		* Updates the texture debugger.
		* @param p_deltaTime
		*/
		void Update(float p_deltaTime);

	private:
		EScaleMode m_scaleMode = EScaleMode::ONE_TO_ONE;
		WpUI::Widgets::Selection::ComboBox& m_textureSelector;
		WpUI::Widgets::Selection::ComboBox& m_scaleSelector;
		WpUI::Widgets::Visual::Image& m_image;
		WpTools::Eventing::ListenerID m_creationListenerID;
		WpTools::Eventing::ListenerID m_destructionListenerID;
		WpTools::Utils::OptRef<const WpRendering::Graphics::Texture> m_selectedTexture;
	};
}
