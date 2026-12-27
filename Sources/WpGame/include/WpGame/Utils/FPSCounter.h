/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpUI/Panels/PanelUndecorated.h>
#include <WpUI/Widgets/Texts/TextColored.h>

#include <WpWindowing/Window.h>

namespace WpGame::Utils
{
	/**
	* Panel that display the framerate
	*/
	class FPSCounter : public WpUI::Panels::PanelUndecorated
	{
	public:
		/**
		* Constructor
		* @param p_window
		*/
		FPSCounter(WpWindowing::Window& p_window);

		/**
		* Update the data
		* @param p_deltaTime
		*/
		void Update(float p_deltaTime);

	private:
		WpUI::Widgets::Texts::TextColored m_text;

		WpWindowing::Window& m_window;
		float m_elapsed = 0.0f;
		uint32_t m_frames = 0;
	};
}