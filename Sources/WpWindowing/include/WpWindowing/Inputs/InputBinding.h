/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpWindowing/Inputs/EGamepadAxis.h>
#include <WpWindowing/Inputs/EGamepadButton.h>
#include <WpWindowing/Inputs/EKey.h>
#include <WpWindowing/Inputs/EMouseButton.h>

namespace WpWindowing::Inputs
{
	/**
	* The kind of input a binding listens to
	*/
	enum class EInputBindingType
	{
		KEY				= 0,
		MOUSE_BUTTON	= 1,
		GAMEPAD_BUTTON	= 2,
		GAMEPAD_AXIS	= 3
	};

	/**
	* A single input source bound to an action (e.g. "Jump" <- Space, or
	* "Jump" <- gamepad SOUTH).
	* @note Bindings are compared member-wise, so Unbind needs the very same
	* values that Bind received (see the static factories below).
	*
	* Axis bindings are directional: the same stick axis bound twice with
	* direction +1 and -1 gives two digital/analog actions (e.g. "MoveRight"
	* and "MoveLeft"), so scripts never have to interpret raw axes.
	*/
	struct InputBinding
	{
		EInputBindingType type = EInputBindingType::KEY;

		/** EKey, EMouseButton, EGamepadButton or EGamepadAxis, depending on `type` */
		int code = 0;

		/** Axis bindings only: +1 or -1, the direction of the axis that activates the action */
		float direction = 1.0f;

		/** Axis bindings only: 0..1 dead zone, in the normalized axis space */
		float threshold = 0.25f;

		bool operator==(const InputBinding&) const = default;

		/**
		* Creates a binding listening to a keyboard key
		* @param p_key
		*/
		static InputBinding Key(EKey p_key);

		/**
		* Creates a binding listening to a mouse button
		* @param p_button
		*/
		static InputBinding MouseButton(EMouseButton p_button);

		/**
		* Creates a binding listening to a gamepad button
		* @param p_button
		*/
		static InputBinding GamepadButton(EGamepadButton p_button);

		/**
		* Creates a binding listening to a gamepad axis
		* @param p_axis
		* @param p_direction (+1 or -1: which way of the axis activates the action)
		* @param p_threshold (0..1 dead zone)
		*/
		static InputBinding GamepadAxis(EGamepadAxis p_axis, float p_direction = 1.0f, float p_threshold = 0.25f);
	};
}
