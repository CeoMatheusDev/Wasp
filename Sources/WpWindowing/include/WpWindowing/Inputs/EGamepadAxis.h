/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

namespace WpWindowing::Inputs
{
	/**
	* Gamepad axes.
	* @note The values are the SDL3 SDL_GamepadAxis ones (WpWindowing converts
	* them with a static_cast). Sticks report -1..1 and triggers 0..1; see
	* Gamepad::GetAxisValue.
	*/
	enum class EGamepadAxis
	{
		UNKNOWN			= -1,
		LEFT_X			= 0,
		LEFT_Y			= 1,
		RIGHT_X			= 2,
		RIGHT_Y			= 3,
		LEFT_TRIGGER	= 4,
		RIGHT_TRIGGER	= 5,
		COUNT			= 6
	};
}
