/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpUI/Widgets/Buttons/ButtonImage.h>
#include <WpUI/Panels/PanelWindow.h>

namespace WpEditor::Panels
{
	class Toolbar : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		Toolbar
		(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Custom implementation of the draw method
		*/
		void _Draw_Impl() override;

	private:
		WpUI::Widgets::Buttons::ButtonImage* m_playButton;
		WpUI::Widgets::Buttons::ButtonImage* m_pauseButton;
		WpUI::Widgets::Buttons::ButtonImage* m_stopButton;
		WpUI::Widgets::Buttons::ButtonImage* m_nextButton;
	};
}