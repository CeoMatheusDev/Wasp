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
	* Simple widget to display a selectable text on a panel
	*/
	class TextSelectable : public Text
	{
	public:
		/**
		* Constructor
		* @param p_content
		* @param p_selected
		* @param p_disabled
		*/
		TextSelectable(const std::string& p_content = "", bool p_selected = false, bool p_disabled = false);

	protected:
		virtual void _Draw_Impl() override;

	public:
		bool selected;
		bool disabled;

		WpTools::Eventing::Event<bool> ClickedEvent;
		WpTools::Eventing::Event<> SelectedEvent;
		WpTools::Eventing::Event<> UnselectedEvent;
	};
}