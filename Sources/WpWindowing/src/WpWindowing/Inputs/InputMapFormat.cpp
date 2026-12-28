/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cctype>
#include <charconv>
#include <sstream>
#include <string>

#include "WpWindowing/Inputs/InputMapFormat.h"
#include "WpWindowing/Inputs/InputNames.h"

namespace
{
	using namespace WpWindowing::Inputs;

	std::string_view Trim(std::string_view p_text)
	{
		size_t begin = 0;
		size_t end = p_text.size();

		while (begin < end && std::isspace(static_cast<unsigned char>(p_text[begin])) != 0)
			++begin;

		while (end > begin && std::isspace(static_cast<unsigned char>(p_text[end - 1])) != 0)
			--end;

		return p_text.substr(begin, end - begin);
	}

	/* Type names are compared without the separators and in upper case, so
	* "GamepadAxis", "gamepad_axis" and "GAMEPADAXIS" are the same thing */
	std::string Normalize(std::string_view p_text)
	{
		std::string out;
		out.reserve(p_text.size());

		for (const char character : p_text)
		{
			if (character == '_' || character == '-' || std::isspace(static_cast<unsigned char>(character)) != 0)
				continue;

			out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(character))));
		}

		return out;
	}

	bool ParseFloat(std::string_view p_text, float& p_outValue)
	{
		const std::string_view text = Trim(p_text);

		if (text.empty())
			return false;

		const char* begin = text.data();
		const char* end = text.data() + text.size();
		const auto result = std::from_chars(begin, end, p_outValue);

		return result.ec == std::errc{} && result.ptr == end;
	}

	/* to_string on a float gives 0.250000; the file is read by humans and
	* diffed by git, so the trailing zeros are dropped */
	std::string FormatFloat(float p_value)
	{
		std::string text = std::to_string(p_value);

		if (text.find('.') != std::string::npos)
		{
			text.erase(text.find_last_not_of('0') + 1);

			if (!text.empty() && text.back() == '.')
				text.pop_back();
		}

		return text.empty() ? "0" : text;
	}

	/* A code that is not in the tables (a value added after this build) is
	* written as its number, and the reader accepts numbers back */
	bool IsInteger(std::string_view p_text)
	{
		if (p_text.empty())
			return false;

		for (const char character : p_text)
		{
			if (character == '-' || character == '+')
				continue;

			if (std::isdigit(static_cast<unsigned char>(character)) == 0)
				return false;
		}

		return true;
	}

	bool ParseInteger(std::string_view p_text, int& p_outValue)
	{
		const char* begin = p_text.data();
		const char* end = p_text.data() + p_text.size();
		const auto result = std::from_chars(begin, end, p_outValue);

		return result.ec == std::errc{} && result.ptr == end;
	}

	const char* BindingTypeName(EInputBindingType p_type)
	{
		switch (p_type)
		{
		case EInputBindingType::KEY:            return "Key";
		case EInputBindingType::MOUSE_BUTTON:   return "MouseButton";
		case EInputBindingType::GAMEPAD_BUTTON: return "GamepadButton";
		case EInputBindingType::GAMEPAD_AXIS:   return "GamepadAxis";
		}

		return "Key";
	}

	bool ParseBindingType(std::string_view p_text, EInputBindingType& p_outType)
	{
		const std::string type = Normalize(p_text);

		if (type == "KEY")
			p_outType = EInputBindingType::KEY;
		else if (type == "MOUSEBUTTON")
			p_outType = EInputBindingType::MOUSE_BUTTON;
		else if (type == "GAMEPADBUTTON")
			p_outType = EInputBindingType::GAMEPAD_BUTTON;
		else if (type == "GAMEPADAXIS")
			p_outType = EInputBindingType::GAMEPAD_AXIS;
		else
			return false;

		return true;
	}

	std::string BindingName(const InputBinding& p_binding)
	{
		const char* name = "UNKNOWN";

		switch (p_binding.type)
		{
		case EInputBindingType::KEY:
			name = InputNames::Key(static_cast<EKey>(p_binding.code));
			break;
		case EInputBindingType::MOUSE_BUTTON:
			name = InputNames::MouseButton(static_cast<EMouseButton>(p_binding.code));
			break;
		case EInputBindingType::GAMEPAD_BUTTON:
			name = InputNames::GamepadButton(static_cast<EGamepadButton>(p_binding.code));
			break;
		case EInputBindingType::GAMEPAD_AXIS:
			name = InputNames::GamepadAxis(static_cast<EGamepadAxis>(p_binding.code));
			break;
		}

		return name;
	}

	bool ParseBindingName(EInputBindingType p_type, std::string_view p_text, int& p_outCode)
	{
		if (IsInteger(p_text))
			return ParseInteger(p_text, p_outCode);

		switch (p_type)
		{
		case EInputBindingType::KEY:
		{
			EKey key = EKey::KEY_UNKNOWN;
			const bool parsed = InputNames::ParseKey(p_text, key);
			p_outCode = static_cast<int>(key);
			return parsed;
		}
		case EInputBindingType::MOUSE_BUTTON:
		{
			EMouseButton button = EMouseButton::MOUSE_BUTTON_LEFT;
			const bool parsed = InputNames::ParseMouseButton(p_text, button);
			p_outCode = static_cast<int>(button);
			return parsed;
		}
		case EInputBindingType::GAMEPAD_BUTTON:
		{
			EGamepadButton button = EGamepadButton::UNKNOWN;
			const bool parsed = InputNames::ParseGamepadButton(p_text, button);
			p_outCode = static_cast<int>(button);
			return parsed;
		}
		case EInputBindingType::GAMEPAD_AXIS:
		{
			EGamepadAxis axis = EGamepadAxis::UNKNOWN;
			const bool parsed = InputNames::ParseGamepadAxis(p_text, axis);
			p_outCode = static_cast<int>(axis);
			return parsed;
		}
		}

		return false;
	}

	/* '=' and line breaks would break the file (the left side of the line is
	* the action name, the right side is the binding) */
	std::string SanitizeAction(std::string_view p_action)
	{
		std::string out;
		out.reserve(p_action.size());

		for (const char character : p_action)
		{
			const bool invalid = character == '=' || character == '\n' || character == '\r' || character == ';'
				|| character == '#';

			out.push_back(invalid ? '_' : character);
		}

		return out;
	}
}

std::string WpWindowing::Inputs::InputMapFormat::ToString(const InputBinding& p_binding)
{
	std::string spec = std::string{ BindingTypeName(p_binding.type) } + ":" + BindingName(p_binding);

	if (p_binding.type == EInputBindingType::GAMEPAD_AXIS)
		spec += ":" + FormatFloat(p_binding.direction) + ":" + FormatFloat(p_binding.threshold);

	return spec;
}

bool WpWindowing::Inputs::InputMapFormat::ParseBinding(std::string_view p_spec, InputBinding& p_outBinding, std::string& p_issue)
{
	std::vector<std::string_view> fields;
	std::string_view remaining = p_spec;

	while (true)
	{
		const size_t separator = remaining.find(':');
		fields.push_back(Trim(remaining.substr(0, separator)));

		if (separator == std::string_view::npos)
			break;

		remaining.remove_prefix(separator + 1);
	}

	if (fields.size() < 2)
	{
		p_issue = "expected <Type>:<Name>, got '" + std::string{ Trim(p_spec) } + "'";
		return false;
	}

	if (fields.size() > 4)
	{
		p_issue = "too many fields in '" + std::string{ Trim(p_spec) } + "'";
		return false;
	}

	EInputBindingType type = EInputBindingType::KEY;

	if (!ParseBindingType(fields[0], type))
	{
		p_issue = "unknown binding type '" + std::string{ fields[0] } + "' (Key, MouseButton, GamepadButton, GamepadAxis)";
		return false;
	}

	int code = 0;

	if (!ParseBindingName(type, fields[1], code))
	{
		p_issue = "unknown " + std::string{ BindingTypeName(type) } + " name '" + std::string{ fields[1] } + "'";
		return false;
	}

	if (code < 0)
	{
		p_issue = "'" + std::string{ fields[1] } + "' is not a valid " + std::string{ BindingTypeName(type) };
		return false;
	}

	float direction = 1.0f;
	float threshold = 0.25f;

	if (fields.size() > 2 && !ParseFloat(fields[2], direction))
	{
		p_issue = "direction must be a number, got '" + std::string{ fields[2] } + "'";
		return false;
	}

	if (fields.size() > 3 && !ParseFloat(fields[3], threshold))
	{
		p_issue = "threshold must be a number, got '" + std::string{ fields[3] } + "'";
		return false;
	}

	if (type != EInputBindingType::GAMEPAD_AXIS && fields.size() > 2)
	{
		p_issue = "direction and threshold only apply to GamepadAxis bindings";
		return false;
	}

	struct Setters
	{
		static InputBinding Make(EInputBindingType p_type, int p_code, float p_direction, float p_threshold)
		{
			switch (p_type)
			{
			case EInputBindingType::KEY:
				return InputBinding::Key(static_cast<EKey>(p_code));
			case EInputBindingType::MOUSE_BUTTON:
				return InputBinding::MouseButton(static_cast<EMouseButton>(p_code));
			case EInputBindingType::GAMEPAD_BUTTON:
				return InputBinding::GamepadButton(static_cast<EGamepadButton>(p_code));
			case EInputBindingType::GAMEPAD_AXIS:
				return InputBinding::GamepadAxis(static_cast<EGamepadAxis>(p_code), p_direction, p_threshold);
			}

			return InputBinding::Key(static_cast<EKey>(p_code));
		}
	};

	p_outBinding = Setters::Make(type, code, direction, threshold);
	return true;
}

std::string WpWindowing::Inputs::InputMapFormat::Write(const std::vector<InputMapEntry>& p_entries)
{
	std::string text =
		"; WaspEngine input map - version " + std::to_string(kVersion) + "\n"
		"; <Action> = <Type>:<Name>[:<direction>:<threshold>]\n"
		"; Types: Key, MouseButton, GamepadButton, GamepadAxis\n"
		"; Example: Jump = GamepadAxis:LEFT_X:-1:0.25\n"
		"\n";

	for (const auto& entry : p_entries)
		text += SanitizeAction(entry.action) + " = " + ToString(entry.binding) + "\n";

	return text;
}

std::vector<WpWindowing::Inputs::InputMapEntry> WpWindowing::Inputs::InputMapFormat::Read(std::string_view p_text, InputMapReport& p_report)
{
	std::vector<InputMapEntry> entries;
	std::vector<std::string> actionNames;

	p_report = InputMapReport{};
	p_report.success = true;

	uint32_t lineNumber = 0;
	size_t offset = 0;

	while (offset <= p_text.size())
	{
		const size_t end = p_text.find('\n', offset);
		const std::string_view line = Trim(p_text.substr(offset, end == std::string_view::npos ? std::string_view::npos : end - offset));
		offset = end == std::string_view::npos ? p_text.size() + 1 : end + 1;

		++lineNumber;

		if (line.empty() || line.front() == ';' || line.front() == '#')
			continue;

		const size_t separator = line.find('=');

		if (separator == std::string_view::npos)
		{
			p_report.issues.push_back("line " + std::to_string(lineNumber) + ": missing '='");
			continue;
		}

		const std::string action{ Trim(line.substr(0, separator)) };

		if (Normalize(action) == "VERSION")
		{
			int version = 0;

			if (!ParseInteger(Trim(line.substr(separator + 1)), version) || version < 0)
			{
				p_report.issues.push_back("line " + std::to_string(lineNumber) + ": version must be a number");
				continue;
			}

			if (static_cast<uint32_t>(version) > kVersion)
			{
				p_report.issues.push_back(
					"line " + std::to_string(lineNumber) + ": version " + std::to_string(version)
					+ " is newer than this build (" + std::to_string(kVersion) + "), file ignored"
				);
				p_report.success = false;
				return {};
			}

			continue;
		}

		if (action.empty())
		{
			p_report.issues.push_back("line " + std::to_string(lineNumber) + ": empty action name");
			continue;
		}

		InputBinding binding;
		std::string issue;

		if (!ParseBinding(Trim(line.substr(separator + 1)), binding, issue))
		{
			p_report.issues.push_back("line " + std::to_string(lineNumber) + ": " + issue);
			continue;
		}

		entries.push_back({ action, binding });

		if (std::find(actionNames.begin(), actionNames.end(), action) == actionNames.end())
			actionNames.push_back(action);
	}

	p_report.actions = static_cast<uint32_t>(actionNames.size());
	p_report.bindings = static_cast<uint32_t>(entries.size());
	return entries;
}
