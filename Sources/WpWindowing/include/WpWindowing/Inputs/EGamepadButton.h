/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

namespace WpWindowing::Inputs
{
	/**
	* Gamepad buttons.
	* @note The values are the SDL3 SDL_GamepadButton ones (WpWindowing converts
	* them with a static_cast), so the physical meaning of each face button is
	* resolved by SDL's gamepad mapping database instead of the engine: SOUTH is
	* the bottom button (Xbox A / PlayStation Cross) and NORTH the top one
	* (Xbox Y / PlayStation Triangle) on every controller.
	*/
	enum class EGamepadButton
	{
		UNKNOWN				= -1,
		SOUTH				= 0,	///< Bottom face button (Xbox A, PlayStation Cross)
		EAST				= 1,	///< Right face button (Xbox B, PlayStation Circle)
		WEST				= 2,	///< Left face button (Xbox X, PlayStation Square)
		NORTH				= 3,	///< Top face button (Xbox Y, PlayStation Triangle)
		BACK				= 4,
		GUIDE				= 5,
		START				= 6,
		LEFT_STICK			= 7,
		RIGHT_STICK			= 8,
		LEFT_SHOULDER		= 9,
		RIGHT_SHOULDER		= 10,
		DPAD_UP				= 11,
		DPAD_DOWN			= 12,
		DPAD_LEFT			= 13,
		DPAD_RIGHT			= 14,
		MISC1				= 15,	///< Share/microphone/capture button, when the controller has one
		RIGHT_PADDLE_1		= 16,
		LEFT_PADDLE_1		= 17,
		RIGHT_PADDLE_2		= 18,
		LEFT_PADDLE_2		= 19,
		TOUCHPAD			= 20,	///< PS4/PS5 touchpad click
		MISC2				= 21,
		MISC3				= 22,
		MISC4				= 23,
		MISC5				= 24,
		MISC6				= 25,
		COUNT				= 26
	};
}
