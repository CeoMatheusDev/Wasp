/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cctype>

#include "WpWindowing/Inputs/InputNames.h"

namespace
{
	using namespace WpWindowing::Inputs;

	struct EnumName
	{
		int value;
		const char* name;
	};

	/* One table per enum. Names are upper case because that is what the files
	* are written with; the parser compares case-insensitively. When a value has
	* more than one name (aliases such as MOUSE_BUTTON_1/MOUSE_BUTTON_LEFT) the
	* readable one comes first, which is the one used when writing. */
	constexpr EnumName kKeyNames[] =
	{
		{ static_cast<int>(EKey::KEY_SPACE), "SPACE" },
		{ static_cast<int>(EKey::KEY_APOSTROPHE), "APOSTROPHE" },
		{ static_cast<int>(EKey::KEY_COMMA), "COMMA" },
		{ static_cast<int>(EKey::KEY_MINUS), "MINUS" },
		{ static_cast<int>(EKey::KEY_PERIOD), "PERIOD" },
		{ static_cast<int>(EKey::KEY_SLASH), "SLASH" },
		{ static_cast<int>(EKey::KEY_0), "0" },
		{ static_cast<int>(EKey::KEY_1), "1" },
		{ static_cast<int>(EKey::KEY_2), "2" },
		{ static_cast<int>(EKey::KEY_3), "3" },
		{ static_cast<int>(EKey::KEY_4), "4" },
		{ static_cast<int>(EKey::KEY_5), "5" },
		{ static_cast<int>(EKey::KEY_6), "6" },
		{ static_cast<int>(EKey::KEY_7), "7" },
		{ static_cast<int>(EKey::KEY_8), "8" },
		{ static_cast<int>(EKey::KEY_9), "9" },
		{ static_cast<int>(EKey::KEY_SEMICOLON), "SEMICOLON" },
		{ static_cast<int>(EKey::KEY_EQUAL), "EQUAL" },
		{ static_cast<int>(EKey::KEY_WORLD_1), "WORLD_1" },
		{ static_cast<int>(EKey::KEY_WORLD_2), "WORLD_2" },
		{ static_cast<int>(EKey::KEY_A), "A" },
		{ static_cast<int>(EKey::KEY_B), "B" },
		{ static_cast<int>(EKey::KEY_C), "C" },
		{ static_cast<int>(EKey::KEY_D), "D" },
		{ static_cast<int>(EKey::KEY_E), "E" },
		{ static_cast<int>(EKey::KEY_F), "F" },
		{ static_cast<int>(EKey::KEY_G), "G" },
		{ static_cast<int>(EKey::KEY_H), "H" },
		{ static_cast<int>(EKey::KEY_I), "I" },
		{ static_cast<int>(EKey::KEY_J), "J" },
		{ static_cast<int>(EKey::KEY_K), "K" },
		{ static_cast<int>(EKey::KEY_L), "L" },
		{ static_cast<int>(EKey::KEY_M), "M" },
		{ static_cast<int>(EKey::KEY_N), "N" },
		{ static_cast<int>(EKey::KEY_O), "O" },
		{ static_cast<int>(EKey::KEY_P), "P" },
		{ static_cast<int>(EKey::KEY_Q), "Q" },
		{ static_cast<int>(EKey::KEY_R), "R" },
		{ static_cast<int>(EKey::KEY_S), "S" },
		{ static_cast<int>(EKey::KEY_T), "T" },
		{ static_cast<int>(EKey::KEY_U), "U" },
		{ static_cast<int>(EKey::KEY_V), "V" },
		{ static_cast<int>(EKey::KEY_W), "W" },
		{ static_cast<int>(EKey::KEY_X), "X" },
		{ static_cast<int>(EKey::KEY_Y), "Y" },
		{ static_cast<int>(EKey::KEY_Z), "Z" },
		{ static_cast<int>(EKey::KEY_LEFT_BRACKET), "LEFT_BRACKET" },
		{ static_cast<int>(EKey::KEY_BACKSLASH), "BACKSLASH" },
		{ static_cast<int>(EKey::KEY_RIGHT_BRACKET), "RIGHT_BRACKET" },
		{ static_cast<int>(EKey::KEY_GRAVE_ACCENT), "GRAVE_ACCENT" },
		{ static_cast<int>(EKey::KEY_ESCAPE), "ESCAPE" },
		{ static_cast<int>(EKey::KEY_ENTER), "ENTER" },
		{ static_cast<int>(EKey::KEY_TAB), "TAB" },
		{ static_cast<int>(EKey::KEY_BACKSPACE), "BACKSPACE" },
		{ static_cast<int>(EKey::KEY_INSERT), "INSERT" },
		{ static_cast<int>(EKey::KEY_DELETE), "DELETE" },
		{ static_cast<int>(EKey::KEY_RIGHT), "RIGHT" },
		{ static_cast<int>(EKey::KEY_LEFT), "LEFT" },
		{ static_cast<int>(EKey::KEY_DOWN), "DOWN" },
		{ static_cast<int>(EKey::KEY_UP), "UP" },
		{ static_cast<int>(EKey::KEY_PAGE_UP), "PAGE_UP" },
		{ static_cast<int>(EKey::KEY_PAGE_DOWN), "PAGE_DOWN" },
		{ static_cast<int>(EKey::KEY_HOME), "HOME" },
		{ static_cast<int>(EKey::KEY_END), "END" },
		{ static_cast<int>(EKey::KEY_CAPS_LOCK), "CAPS_LOCK" },
		{ static_cast<int>(EKey::KEY_SCROLL_LOCK), "SCROLL_LOCK" },
		{ static_cast<int>(EKey::KEY_NUM_LOCK), "NUM_LOCK" },
		{ static_cast<int>(EKey::KEY_PRINT_SCREEN), "PRINT_SCREEN" },
		{ static_cast<int>(EKey::KEY_PAUSE), "PAUSE" },
		{ static_cast<int>(EKey::KEY_F1), "F1" },
		{ static_cast<int>(EKey::KEY_F2), "F2" },
		{ static_cast<int>(EKey::KEY_F3), "F3" },
		{ static_cast<int>(EKey::KEY_F4), "F4" },
		{ static_cast<int>(EKey::KEY_F5), "F5" },
		{ static_cast<int>(EKey::KEY_F6), "F6" },
		{ static_cast<int>(EKey::KEY_F7), "F7" },
		{ static_cast<int>(EKey::KEY_F8), "F8" },
		{ static_cast<int>(EKey::KEY_F9), "F9" },
		{ static_cast<int>(EKey::KEY_F10), "F10" },
		{ static_cast<int>(EKey::KEY_F11), "F11" },
		{ static_cast<int>(EKey::KEY_F12), "F12" },
		{ static_cast<int>(EKey::KEY_F13), "F13" },
		{ static_cast<int>(EKey::KEY_F14), "F14" },
		{ static_cast<int>(EKey::KEY_F15), "F15" },
		{ static_cast<int>(EKey::KEY_F16), "F16" },
		{ static_cast<int>(EKey::KEY_F17), "F17" },
		{ static_cast<int>(EKey::KEY_F18), "F18" },
		{ static_cast<int>(EKey::KEY_F19), "F19" },
		{ static_cast<int>(EKey::KEY_F20), "F20" },
		{ static_cast<int>(EKey::KEY_F21), "F21" },
		{ static_cast<int>(EKey::KEY_F22), "F22" },
		{ static_cast<int>(EKey::KEY_F23), "F23" },
		{ static_cast<int>(EKey::KEY_F24), "F24" },
		{ static_cast<int>(EKey::KEY_F25), "F25" },
		{ static_cast<int>(EKey::KEY_KP_0), "KP_0" },
		{ static_cast<int>(EKey::KEY_KP_1), "KP_1" },
		{ static_cast<int>(EKey::KEY_KP_2), "KP_2" },
		{ static_cast<int>(EKey::KEY_KP_3), "KP_3" },
		{ static_cast<int>(EKey::KEY_KP_4), "KP_4" },
		{ static_cast<int>(EKey::KEY_KP_5), "KP_5" },
		{ static_cast<int>(EKey::KEY_KP_6), "KP_6" },
		{ static_cast<int>(EKey::KEY_KP_7), "KP_7" },
		{ static_cast<int>(EKey::KEY_KP_8), "KP_8" },
		{ static_cast<int>(EKey::KEY_KP_9), "KP_9" },
		{ static_cast<int>(EKey::KEY_KP_DECIMAL), "KP_DECIMAL" },
		{ static_cast<int>(EKey::KEY_KP_DIVIDE), "KP_DIVIDE" },
		{ static_cast<int>(EKey::KEY_KP_MULTIPLY), "KP_MULTIPLY" },
		{ static_cast<int>(EKey::KEY_KP_SUBTRACT), "KP_SUBTRACT" },
		{ static_cast<int>(EKey::KEY_KP_ADD), "KP_ADD" },
		{ static_cast<int>(EKey::KEY_KP_ENTER), "KP_ENTER" },
		{ static_cast<int>(EKey::KEY_KP_EQUAL), "KP_EQUAL" },
		{ static_cast<int>(EKey::KEY_LEFT_SHIFT), "LEFT_SHIFT" },
		{ static_cast<int>(EKey::KEY_LEFT_CONTROL), "LEFT_CONTROL" },
		{ static_cast<int>(EKey::KEY_LEFT_ALT), "LEFT_ALT" },
		{ static_cast<int>(EKey::KEY_LEFT_SUPER), "LEFT_SUPER" },
		{ static_cast<int>(EKey::KEY_RIGHT_SHIFT), "RIGHT_SHIFT" },
		{ static_cast<int>(EKey::KEY_RIGHT_CONTROL), "RIGHT_CONTROL" },
		{ static_cast<int>(EKey::KEY_RIGHT_ALT), "RIGHT_ALT" },
		{ static_cast<int>(EKey::KEY_RIGHT_SUPER), "RIGHT_SUPER" },
		{ static_cast<int>(EKey::KEY_MENU), "MENU" },
	};

	constexpr EnumName kMouseNames[] =
	{
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_LEFT), "LEFT" },
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_1), "1" },
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_RIGHT), "RIGHT" },
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_2), "2" },
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_MIDDLE), "MIDDLE" },
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_3), "3" },
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_4), "4" },
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_5), "5" },
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_6), "6" },
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_7), "7" },
		{ static_cast<int>(EMouseButton::MOUSE_BUTTON_8), "8" },
	};

	constexpr EnumName kGamepadButtonNames[] =
	{
		{ static_cast<int>(EGamepadButton::SOUTH), "SOUTH" },
		{ static_cast<int>(EGamepadButton::EAST), "EAST" },
		{ static_cast<int>(EGamepadButton::WEST), "WEST" },
		{ static_cast<int>(EGamepadButton::NORTH), "NORTH" },
		{ static_cast<int>(EGamepadButton::BACK), "BACK" },
		{ static_cast<int>(EGamepadButton::GUIDE), "GUIDE" },
		{ static_cast<int>(EGamepadButton::START), "START" },
		{ static_cast<int>(EGamepadButton::LEFT_STICK), "LEFT_STICK" },
		{ static_cast<int>(EGamepadButton::RIGHT_STICK), "RIGHT_STICK" },
		{ static_cast<int>(EGamepadButton::LEFT_SHOULDER), "LEFT_SHOULDER" },
		{ static_cast<int>(EGamepadButton::RIGHT_SHOULDER), "RIGHT_SHOULDER" },
		{ static_cast<int>(EGamepadButton::DPAD_UP), "DPAD_UP" },
		{ static_cast<int>(EGamepadButton::DPAD_DOWN), "DPAD_DOWN" },
		{ static_cast<int>(EGamepadButton::DPAD_LEFT), "DPAD_LEFT" },
		{ static_cast<int>(EGamepadButton::DPAD_RIGHT), "DPAD_RIGHT" },
		{ static_cast<int>(EGamepadButton::MISC1), "MISC1" },
		{ static_cast<int>(EGamepadButton::RIGHT_PADDLE_1), "RIGHT_PADDLE_1" },
		{ static_cast<int>(EGamepadButton::LEFT_PADDLE_1), "LEFT_PADDLE_1" },
		{ static_cast<int>(EGamepadButton::RIGHT_PADDLE_2), "RIGHT_PADDLE_2" },
		{ static_cast<int>(EGamepadButton::LEFT_PADDLE_2), "LEFT_PADDLE_2" },
		{ static_cast<int>(EGamepadButton::TOUCHPAD), "TOUCHPAD" },
		{ static_cast<int>(EGamepadButton::MISC2), "MISC2" },
		{ static_cast<int>(EGamepadButton::MISC3), "MISC3" },
		{ static_cast<int>(EGamepadButton::MISC4), "MISC4" },
		{ static_cast<int>(EGamepadButton::MISC5), "MISC5" },
		{ static_cast<int>(EGamepadButton::MISC6), "MISC6" },
	};

	constexpr EnumName kGamepadAxisNames[] =
	{
		{ static_cast<int>(EGamepadAxis::LEFT_X), "LEFT_X" },
		{ static_cast<int>(EGamepadAxis::LEFT_Y), "LEFT_Y" },
		{ static_cast<int>(EGamepadAxis::RIGHT_X), "RIGHT_X" },
		{ static_cast<int>(EGamepadAxis::RIGHT_Y), "RIGHT_Y" },
		{ static_cast<int>(EGamepadAxis::LEFT_TRIGGER), "LEFT_TRIGGER" },
		{ static_cast<int>(EGamepadAxis::RIGHT_TRIGGER), "RIGHT_TRIGGER" },
	};

	bool EqualsIgnoreCase(std::string_view p_left, std::string_view p_right)
	{
		if (p_left.size() != p_right.size())
			return false;

		for (size_t i = 0; i < p_left.size(); ++i)
		{
			const auto left = static_cast<unsigned char>(p_left[i]);
			const auto right = static_cast<unsigned char>(p_right[i]);

			if (std::toupper(left) != std::toupper(right))
				return false;
		}

		return true;
	}

	template<size_t Size>
	const char* NameOf(const EnumName (&p_table)[Size], int p_value)
	{
		for (const auto& entry : p_table)
		{
			if (entry.value == p_value)
				return entry.name;
		}

		return "UNKNOWN";
	}

	template<size_t Size, typename T>
	bool Parse(const EnumName (&p_table)[Size], std::string_view p_name, T& p_out)
	{
		for (const auto& entry : p_table)
		{
			if (EqualsIgnoreCase(p_name, entry.name))
			{
				p_out = static_cast<T>(entry.value);
				return true;
			}
		}

		return false;
	}
}

namespace WpWindowing::Inputs
{
	const char* InputNames::Key(EKey p_value)
	{
		return NameOf(kKeyNames, static_cast<int>(p_value));
	}

	bool InputNames::ParseKey(std::string_view p_name, EKey& p_out)
	{
		if (Parse(kKeyNames, p_name, p_out))
			return true;

		if (EqualsIgnoreCase(p_name, "UNKNOWN"))
		{
			p_out = EKey::KEY_UNKNOWN;
			return true;
		}

		return false;
	}

	const char* InputNames::MouseButton(EMouseButton p_value)
	{
		return NameOf(kMouseNames, static_cast<int>(p_value));
	}

	bool InputNames::ParseMouseButton(std::string_view p_name, EMouseButton& p_out)
	{
		if (Parse(kMouseNames, p_name, p_out))
			return true;

		if (EqualsIgnoreCase(p_name, "UNKNOWN"))
		{
			p_out = EMouseButton::MOUSE_BUTTON_LEFT;
			return true;
		}

		return false;
	}

	const char* InputNames::GamepadButton(EGamepadButton p_value)
	{
		return NameOf(kGamepadButtonNames, static_cast<int>(p_value));
	}

	bool InputNames::ParseGamepadButton(std::string_view p_name, EGamepadButton& p_out)
	{
		if (Parse(kGamepadButtonNames, p_name, p_out))
			return true;

		if (EqualsIgnoreCase(p_name, "UNKNOWN"))
		{
			p_out = EGamepadButton::UNKNOWN;
			return true;
		}

		return false;
	}

	const char* InputNames::GamepadAxis(EGamepadAxis p_value)
	{
		return NameOf(kGamepadAxisNames, static_cast<int>(p_value));
	}

	bool InputNames::ParseGamepadAxis(std::string_view p_name, EGamepadAxis& p_out)
	{
		if (Parse(kGamepadAxisNames, p_name, p_out))
			return true;

		if (EqualsIgnoreCase(p_name, "UNKNOWN"))
		{
			p_out = EGamepadAxis::UNKNOWN;
			return true;
		}

		return false;
	}

}
