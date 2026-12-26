/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <string>

#include <WpUI/Settings/EDirection.h>
#include <WpUI/Widgets/Buttons/AButton.h>

namespace WpUI::Widgets::Buttons
{
	/**
	* Button widget with an arrow image
	*/
	class ButtonArrow : public AButton
	{
	public:
		/**
		* Create the button
		* @param p_direction
		*/
		ButtonArrow(Settings::EDirection p_direction = Settings::EDirection::NONE);

	protected:
		void _Draw_Impl() wperride;

	public:
		Settings::EDirection direction;
	};
}