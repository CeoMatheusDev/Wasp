/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <string>

#include <WpTools/Eventing/Event.h>

#include "WpUI/Widgets/AWidget.h"

namespace WpUI::Widgets::Buttons
{
	/**
	* Base class for any button widget
	*/
	class AButton : public AWidget
	{
	protected:
		void _Draw_Impl() wperride = 0;

	public:
		WpTools::Eventing::Event<> ClickedEvent;
	};
}