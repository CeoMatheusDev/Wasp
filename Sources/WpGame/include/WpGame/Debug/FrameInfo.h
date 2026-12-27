/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#ifdef _DEBUG

#include <WpWindowing/Window.h>

#include <WpRendering/Data/FrameInfo.h>

#include <WpUI/Panels/PanelUndecorated.h>
#include <WpUI/Widgets/Texts/TextColored.h>

namespace WpGame::Debug
{
	/**
	* Panel that display information about the frame
	*/
	class FrameInfo : public WpUI::Panels::PanelUndecorated
	{
	public:
		/**
		* Constructor
		* @param p_window
		*/
		FrameInfo(WpWindowing::Window& p_window);

		/**
		* Update the data
		* @param p_frameInfo
		*/
		void Update(const WpRendering::Data::FrameInfo& p_frameInfo);

	private:
		WpWindowing::Window& m_window;

		WpUI::Widgets::Texts::TextColored& m_batchText;
		WpUI::Widgets::Texts::TextColored& m_instanceText;
		WpUI::Widgets::Texts::TextColored& m_polyText;
		WpUI::Widgets::Texts::TextColored& m_vertexText;
	};
}

#endif