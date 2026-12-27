/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpTools/Eventing/Event.h>

#include "WpUI/Widgets/Texts/Text.h"

namespace WpUI::Widgets::Texts
{
	/**
	* Widget to display text on a panel that is also clickable
	*/
	class TextClickable : public Text
	{
	public:
		/**
		* Constructor
		* @param p_content
		*/
		TextClickable(const std::string& p_content = "");

	protected:
		virtual void _Draw_Impl() override;

	public:
		WpTools::Eventing::Event<> ClickedEvent;
		WpTools::Eventing::Event<> DoubleClickedEvent;
	};
}