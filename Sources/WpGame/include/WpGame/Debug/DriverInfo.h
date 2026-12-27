/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#ifdef _DEBUG

#include <WpRendering/Context/Driver.h>
#include <WpWindowing/Window.h>

#include <WpUI/Panels/PanelUndecorated.h>
#include <WpUI/Widgets/Texts/TextColored.h>

namespace WpGame::Debug
{
	/**
	* Panel that display information about the driver (hardware and software)
	*/
	class DriverInfo : public WpUI::Panels::PanelUndecorated
	{
	public:
		/**
		* Constructor
		* @param p_driver
		* @param p_window
		*/
		DriverInfo(WpRendering::Context::Driver& p_rdriver, WpWindowing::Window& p_window);


        /**
        * Update the data
        */
        void Update();

    private:
        WpWindowing::Window& m_window;
	};
}

#endif