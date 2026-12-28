/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>

#include "WpWindowing/Inputs/InputBinding.h"

WpWindowing::Inputs::InputBinding WpWindowing::Inputs::InputBinding::Key(EKey p_key)
{
	InputBinding binding;
	binding.type = EInputBindingType::KEY;
	binding.code = static_cast<int>(p_key);
	return binding;
}

WpWindowing::Inputs::InputBinding WpWindowing::Inputs::InputBinding::MouseButton(EMouseButton p_button)
{
	InputBinding binding;
	binding.type = EInputBindingType::MOUSE_BUTTON;
	binding.code = static_cast<int>(p_button);
	return binding;
}

WpWindowing::Inputs::InputBinding WpWindowing::Inputs::InputBinding::GamepadButton(EGamepadButton p_button)
{
	InputBinding binding;
	binding.type = EInputBindingType::GAMEPAD_BUTTON;
	binding.code = static_cast<int>(p_button);
	return binding;
}

WpWindowing::Inputs::InputBinding WpWindowing::Inputs::InputBinding::GamepadAxis(EGamepadAxis p_axis, float p_direction, float p_threshold)
{
	InputBinding binding;
	binding.type = EInputBindingType::GAMEPAD_AXIS;
	binding.code = static_cast<int>(p_axis);
	binding.direction = p_direction < 0.0f ? -1.0f : 1.0f;
	binding.threshold = std::clamp(p_threshold, 0.0f, 1.0f);
	return binding;
}
