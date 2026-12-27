/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string>

#include <WpMaths/FVector2.h>

#include <WpUI/Widgets/Buttons/AButton.h>
#include <WpUI/Types/ColorEffector.h>
#include <WpUI/Styling/Style.h>

namespace WpUI::Widgets::Buttons
{
	/**
	* Simple button widget
	*/
	class Button : public AButton
	{
	public:
		/**
		* Constructor
		* @param p_label
		* @param p_size
		* @param p_disabled
		*/
		Button(const std::string& p_label = "", const WpMaths::FVector2& p_size = WpMaths::FVector2(0.f, 0.f), bool p_disabled = false);

	protected:
		void _Draw_Impl() override;

	public:
		std::string label;
		WpMaths::FVector2 size;
		bool disabled = false;

		Types::ColorEffector backgroundColor = WPUI_STYLE(Button);
		Types::ColorEffector hoveredBackgroundColor = WPUI_STYLE(ButtonHovered);
		Types::ColorEffector clickedBackgroundColor = WPUI_STYLE(ButtonActive);
		Types::ColorEffector textColor = WPUI_STYLE(Text);
	};
}
