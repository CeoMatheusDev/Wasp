#pragma once

#include "WpUI/Widgets/Texts/Text.h"
#include "WpUI/Types/ColorEffector.h"
#include "WpUI/Styling/Style.h"

namespace WpUI::Widgets::Texts
{
	/**
	* Widget to display text on a panel that can be colored
	*/
	class TextColored : public Text
	{
	public:
		/**
		* Constructor
		* @param p_content
		* @param p_color   When omitted, defaults to the style's Text color.
		*/
		TextColored(const std::string& p_content = "", const Types::ColorEffector& p_color = WPUI_STYLE(Text));

	public:
		Types::ColorEffector color = WPUI_STYLE(Text);

	protected:
		virtual void _Draw_Impl() override;
	};
}
