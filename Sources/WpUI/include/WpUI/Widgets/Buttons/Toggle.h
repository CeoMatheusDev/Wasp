/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string>

#include <WpTools/Eventing/Event.h>

#include <WpUI/Types/ColorEffector.h>
#include <WpUI/Styling/Style.h>
#include <WpUI/Widgets/AWidget.h>

namespace WpUI::Widgets::Buttons
{
	/**
	* A two-state segmented toggle.
	* Clicking anywhere toggles between state A (false) and state B (true).
	*/
	class Toggle : public AWidget
	{
	public:
		/**
		* Constructor
		* @param p_labelA  Label for the first state (false)
		* @param p_labelB  Label for the second state (true)
		* @param p_state   Initial state (false = A active, true = B active)
		*/
		Toggle(const std::string& p_labelA = "A", const std::string& p_labelB = "B", bool p_state = false);

	protected:
		void _Draw_Impl() override;

	public:
		std::string labelA;
		std::string labelB;
		bool state = false;

		Types::ColorEffector activeColor = WPUI_STYLE(WarningButton);
		Types::ColorEffector activeHoveredColor = WPUI_STYLE(WarningButtonHovered);
		Types::ColorEffector activePressedColor = WPUI_STYLE(WarningButtonActive);
		Types::ColorEffector inactiveColor = WPUI_STYLE(Button);
		Types::ColorEffector inactiveHoveredColor = WPUI_STYLE(ButtonHovered);
		Types::ColorEffector inactivePressedColor = WPUI_STYLE(ButtonActive);

		WpTools::Eventing::Event<bool> StateChangedEvent; // true = B active
	};
}
