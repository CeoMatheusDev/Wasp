/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string_view>

#include <WpWindowing/Inputs/EGamepadAxis.h>
#include <WpWindowing/Inputs/EGamepadButton.h>
#include <WpWindowing/Inputs/EKey.h>
#include <WpWindowing/Inputs/EMouseButton.h>

namespace WpWindowing::Inputs
{
	/**
	* Text names of the input enumerations, used by the input map file (and by
	* anything that has to show a key to the user).
	*
	* The names are the enumerator names without their prefix: EKey::KEY_SPACE
	* is "SPACE", EMouseButton::MOUSE_BUTTON_LEFT is "LEFT",
	* EGamepadButton::SOUTH is "SOUTH" and EGamepadAxis::LEFT_X is "LEFT_X".
	* Parsing is case-insensitive and every alias is accepted
	* (MOUSE_BUTTON_1 is "LEFT", "1" and "MOUSE_BUTTON_1"). When a value has
	* several names, the readable one is returned (see the .cpp).
	*
	* These helpers have no SDL dependency on purpose: they are shared by the
	* file format, which must be testable without a window.
	*/
	class InputNames
	{
	public:
		/**
		* Returns the name of a key ("UNKNOWN" for anything not in the table)
		* @param p_key
		*/
		static const char* Key(EKey p_key);

		/**
		* Resolves a key name
		* @param p_name (case-insensitive)
		* @param p_outKey
		* @return false if the name is not a key
		*/
		static bool ParseKey(std::string_view p_name, EKey& p_outKey);

		/**
		* Returns the name of a mouse button ("UNKNOWN" when unknown)
		* @param p_button
		*/
		static const char* MouseButton(EMouseButton p_button);

		/**
		* Resolves a mouse button name
		* @param p_name (case-insensitive)
		* @param p_outButton
		* @return false if the name is not a mouse button
		*/
		static bool ParseMouseButton(std::string_view p_name, EMouseButton& p_outButton);

		/**
		* Returns the name of a gamepad button ("UNKNOWN" when unknown)
		* @param p_button
		*/
		static const char* GamepadButton(EGamepadButton p_button);

		/**
		* Resolves a gamepad button name
		* @param p_name (case-insensitive)
		* @param p_outButton
		* @return false if the name is not a gamepad button
		*/
		static bool ParseGamepadButton(std::string_view p_name, EGamepadButton& p_outButton);

		/**
		* Returns the name of a gamepad axis ("UNKNOWN" when unknown)
		* @param p_axis
		*/
		static const char* GamepadAxis(EGamepadAxis p_axis);

		/**
		* Resolves a gamepad axis name
		* @param p_name (case-insensitive)
		* @param p_outAxis
		* @return false if the name is not a gamepad axis
		*/
		static bool ParseGamepadAxis(std::string_view p_name, EGamepadAxis& p_outAxis);
	};
}
