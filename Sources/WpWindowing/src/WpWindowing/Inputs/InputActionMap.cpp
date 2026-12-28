/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "WpWindowing/Inputs/InputActionMap.h"

WpWindowing::Inputs::InputActionMap::InputActionMap(InputManager& p_inputManager) :
	m_inputManager(p_inputManager)
{
	m_frameClearedListener = m_inputManager.FrameClearedEvent.AddListener(std::bind(&InputActionMap::OnFrameCleared, this));
}

WpWindowing::Inputs::InputActionMap::~InputActionMap()
{
	m_inputManager.FrameClearedEvent.RemoveListener(m_frameClearedListener);
}

void WpWindowing::Inputs::InputActionMap::Bind(const std::string& p_action, const InputBinding& p_binding)
{
	auto& bindings = m_bindings[p_action];

	if (std::find(bindings.begin(), bindings.end(), p_binding) != bindings.end())
		return;

	bindings.push_back(p_binding);
	m_wasActive[p_action] = IsActionDown(p_action);
}

bool WpWindowing::Inputs::InputActionMap::Unbind(const std::string& p_action, const InputBinding& p_binding)
{
	const auto action = m_bindings.find(p_action);
	if (action == m_bindings.end())
		return false;

	auto& bindings = action->second;
	const auto found = std::find(bindings.begin(), bindings.end(), p_binding);
	if (found == bindings.end())
		return false;

	bindings.erase(found);

	if (bindings.empty())
	{
		m_bindings.erase(action);
		m_wasActive.erase(p_action);
	}

	return true;
}

bool WpWindowing::Inputs::InputActionMap::UnbindAll(const std::string& p_action)
{
	m_wasActive.erase(p_action);
	return m_bindings.erase(p_action) > 0;
}

void WpWindowing::Inputs::InputActionMap::Clear()
{
	m_bindings.clear();
	m_wasActive.clear();
}

bool WpWindowing::Inputs::InputActionMap::IsBound(const std::string& p_action) const
{
	const auto action = m_bindings.find(p_action);
	return action != m_bindings.end() && !action->second.empty();
}

std::vector<WpWindowing::Inputs::InputBinding> WpWindowing::Inputs::InputActionMap::GetBindings(const std::string& p_action) const
{
	const auto action = m_bindings.find(p_action);
	return action != m_bindings.end() ? action->second : std::vector<InputBinding>{};
}

std::vector<std::string> WpWindowing::Inputs::InputActionMap::GetActions() const
{
	std::vector<std::string> actions;
	actions.reserve(m_bindings.size());

	for (const auto& [action, bindings] : m_bindings)
	{
		if (!bindings.empty())
			actions.push_back(action);
	}

	/* Sorted so GetActions (and therefore SaveToFile) is deterministic: the map
	 * is an unordered_map, and a file whose lines change order on every save
	 * would show up as a diff for no reason */
	std::sort(actions.begin(), actions.end());
	return actions;
}

WpWindowing::Inputs::InputMapReport WpWindowing::Inputs::InputActionMap::LoadFromFile(const std::string& p_path, bool p_clearExisting)
{
	std::ifstream file(p_path, std::ios::binary);
	InputMapReport report;

	if (!file)
	{
		report.issues.push_back("could not open " + p_path);
		return report;
	}

	const std::string text{
		std::istreambuf_iterator<char>(file),
		std::istreambuf_iterator<char>()
	};

	const std::vector<InputMapEntry> entries = InputMapFormat::Read(text, report);

	/* An unusable file (unknown version) must not wipe a map that was built in
	 * code: only a readable file replaces it */
	if (!report.success)
		return report;

	if (p_clearExisting)
		Clear();

	for (const auto& entry : entries)
		Bind(entry.action, entry.binding);

	return report;
}

bool WpWindowing::Inputs::InputActionMap::SaveToFile(const std::string& p_path) const
{
	std::vector<InputMapEntry> entries;

	for (const auto& action : GetActions())
	{
		for (const auto& binding : GetBindings(action))
			entries.push_back({ action, binding });
	}

	if (const std::filesystem::path path{ p_path }; path.has_parent_path())
		std::filesystem::create_directories(path.parent_path());

	std::ofstream file(p_path, std::ios::binary | std::ios::trunc);

	if (!file)
		return false;

	file << InputMapFormat::Write(entries);
	return true;
}

bool WpWindowing::Inputs::InputActionMap::IsActionDown(const std::string& p_action) const
{
	return GetActionValue(p_action) > 0.0f;
}

bool WpWindowing::Inputs::InputActionMap::IsActionPressed(const std::string& p_action) const
{
	if (!IsActionDown(p_action))
		return false;

	const auto wasActive = m_wasActive.find(p_action);
	return wasActive == m_wasActive.end() || !wasActive->second;
}

bool WpWindowing::Inputs::InputActionMap::IsActionReleased(const std::string& p_action) const
{
	if (IsActionDown(p_action))
		return false;

	const auto wasActive = m_wasActive.find(p_action);
	return wasActive != m_wasActive.end() && wasActive->second;
}

float WpWindowing::Inputs::InputActionMap::GetActionValue(const std::string& p_action) const
{
	const auto action = m_bindings.find(p_action);
	if (action == m_bindings.end())
		return 0.0f;

	float value = 0.0f;

	/* Bindings are independent (a key is on or off, a stick is analog): the
	 * strongest one wins, so binding two sources never doubles the value */
	for (const auto& binding : action->second)
		value = std::max(value, GetBindingValue(binding));

	return value;
}

float WpWindowing::Inputs::InputActionMap::GetBindingValue(const InputBinding& p_binding) const
{
	switch (p_binding.type)
	{
	case EInputBindingType::KEY:
		return m_inputManager.GetKeyState(static_cast<EKey>(p_binding.code)) == EKeyState::KEY_DOWN ? 1.0f : 0.0f;

	case EInputBindingType::MOUSE_BUTTON:
		return m_inputManager.GetMouseButtonState(static_cast<EMouseButton>(p_binding.code)) == EMouseButtonState::MOUSE_DOWN ? 1.0f : 0.0f;

	case EInputBindingType::GAMEPAD_BUTTON:
		return m_inputManager.GetGamepadButtonState(static_cast<EGamepadButton>(p_binding.code)) ? 1.0f : 0.0f;

	case EInputBindingType::GAMEPAD_AXIS:
	{
		const float axisValue = m_inputManager.GetGamepadAxisValue(static_cast<EGamepadAxis>(p_binding.code)) *
			(p_binding.direction < 0.0f ? -1.0f : 1.0f);

		if (axisValue <= p_binding.threshold)
			return 0.0f;

		const float remainingRange = 1.0f - p_binding.threshold;
		return remainingRange > 0.0f ? (axisValue - p_binding.threshold) / remainingRange : 1.0f;
	}

	default:
		return 0.0f;
	}
}

void WpWindowing::Inputs::InputActionMap::OnFrameCleared()
{
	for (const auto& [action, bindings] : m_bindings)
		m_wasActive[action] = IsActionDown(action);
}
