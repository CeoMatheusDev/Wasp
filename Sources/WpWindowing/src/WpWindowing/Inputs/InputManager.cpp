/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <SDL3/SDL.h>

#include "WpWindowing/Context/Device.h"
#include "WpWindowing/Inputs/InputManager.h"
#include "WpWindowing/Inputs/KeyMapping.h"

namespace
{
	const std::string kNoGamepadName;

	/* Touch devices are enumerated by SDL (there is no cheap "is there a touch
	 * screen" query): the array is owned by the caller and must be freed */
	uint32_t CountTouchDevices()
	{
		int count = 0;
		SDL_TouchID* devices = SDL_GetTouchDevices(&count);
		if (devices)
			SDL_free(devices);

		return count > 0 ? static_cast<uint32_t>(count) : 0u;
	}
}

WpWindowing::Inputs::InputManager::InputManager(Window& p_window) :
	m_window(p_window),
	m_scrollData{ 0.0, 0.0 }
{
	m_keyPressedListener = m_window.KeyPressedEvent.AddListener(std::bind(&InputManager::OnKeyPressed, this, std::placeholders::_1));
	m_keyReleasedListener = m_window.KeyReleasedEvent.AddListener(std::bind(&InputManager::OnKeyReleased, this, std::placeholders::_1));
	m_mouseButtonPressedListener = m_window.MouseButtonPressedEvent.AddListener(std::bind(&InputManager::OnMouseButtonPressed, this, std::placeholders::_1));
	m_mouseButtonReleasedListener = m_window.MouseButtonReleasedEvent.AddListener(std::bind(&InputManager::OnMouseButtonReleased, this, std::placeholders::_1));
	m_mouseScrollListener = m_window.MouseScrollEvent.AddListener(std::bind(&InputManager::OnMouseScroll, this, std::placeholders::_1, std::placeholders::_2));

	/* Gamepads are device (not window) resources: the events come from the
	 * device, which is also what opens the controllers that were already
	 * plugged in when SDL initialized (SDL reports them with GAMEPAD_ADDED
	 * during startup) */
	auto& device = m_window.GetDevice();
	m_gamepadSubsystemAvailable = device.IsGamepadSubsystemAvailable();
	m_gamepadConnectedListener = device.GamepadConnectedEvent.AddListener(std::bind(&InputManager::OnGamepadConnected, this, std::placeholders::_1));
	m_gamepadDisconnectedListener = device.GamepadDisconnectedEvent.AddListener(std::bind(&InputManager::OnGamepadDisconnected, this, std::placeholders::_1));
	m_gamepadButtonListener = device.GamepadButtonEvent.AddListener(std::bind(&InputManager::OnGamepadButton, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

	/* Touch is per window (SDL routes a finger to the window underneath it),
	 * so the four finger events are window events like the mouse ones */
	m_touchDownListener = m_window.TouchDownEvent.AddListener(std::bind(&InputManager::OnTouchDown, this, std::placeholders::_1));
	m_touchMotionListener = m_window.TouchMotionEvent.AddListener(std::bind(&InputManager::OnTouchMotion, this, std::placeholders::_1));
	m_touchUpListener = m_window.TouchUpEvent.AddListener(std::bind(&InputManager::OnTouchReleased, this, std::placeholders::_1));
	m_touchCanceledListener = m_window.TouchCanceledEvent.AddListener(std::bind(&InputManager::OnTouchReleased, this, std::placeholders::_1));
}

WpWindowing::Inputs::InputManager::~InputManager()
{
	m_window.KeyPressedEvent.RemoveListener(m_keyPressedListener);
	m_window.KeyReleasedEvent.RemoveListener(m_keyReleasedListener);
	m_window.MouseButtonPressedEvent.RemoveListener(m_mouseButtonPressedListener);
	m_window.MouseButtonReleasedEvent.RemoveListener(m_mouseButtonReleasedListener);
	m_window.MouseScrollEvent.RemoveListener(m_mouseScrollListener);
	m_window.TouchDownEvent.RemoveListener(m_touchDownListener);
	m_window.TouchMotionEvent.RemoveListener(m_touchMotionListener);
	m_window.TouchUpEvent.RemoveListener(m_touchUpListener);
	m_window.TouchCanceledEvent.RemoveListener(m_touchCanceledListener);

	auto& device = m_window.GetDevice();
	device.GamepadConnectedEvent.RemoveListener(m_gamepadConnectedListener);
	device.GamepadDisconnectedEvent.RemoveListener(m_gamepadDisconnectedListener);
	device.GamepadButtonEvent.RemoveListener(m_gamepadButtonListener);

	/* Closing the handles here (instead of letting the map die) keeps the SDL
	 * calls in this file, where SDL is included */
	m_gamepads.clear();
}

WpWindowing::Inputs::EKeyState WpWindowing::Inputs::InputManager::GetKeyState(EKey p_key) const
{
	const bool* keyboardState = SDL_GetKeyboardState(nullptr);
	if (!keyboardState)
		return EKeyState::KEY_UP;

	const SDL_Scancode scancode = Detail::ToSDLScancode(p_key);
	return (scancode != SDL_SCANCODE_UNKNOWN && keyboardState[scancode]) ?
		EKeyState::KEY_DOWN : EKeyState::KEY_UP;
}

WpWindowing::Inputs::EMouseButtonState WpWindowing::Inputs::InputManager::GetMouseButtonState(EMouseButton p_button) const
{
	const Uint32 mouseState = SDL_GetMouseState(nullptr, nullptr);
	const uint8_t sdlButton = Detail::ToSdlButton(p_button);

	return (mouseState & SDL_BUTTON_MASK(sdlButton)) ?
		EMouseButtonState::MOUSE_DOWN : EMouseButtonState::MOUSE_UP;
}

bool WpWindowing::Inputs::InputManager::IsKeyPressed(EKey p_key) const
{
	return m_keyPressed.contains(p_key);
}

bool WpWindowing::Inputs::InputManager::IsKeyReleased(EKey p_key) const
{
	return m_keyReleased.contains(p_key);
}

bool WpWindowing::Inputs::InputManager::IsMouseButtonPressed(EMouseButton p_button) const
{
	return m_mouseButtonPressed.contains(p_button);
}

bool WpWindowing::Inputs::InputManager::IsMouseButtonReleased(EMouseButton p_button) const
{
	return m_mouseButtonReleased.contains(p_button);
}

std::pair<double, double> WpWindowing::Inputs::InputManager::GetMousePosition() const
{
	float x = 0.0f, y = 0.0f;
	SDL_GetMouseState(&x, &y);
	return { static_cast<double>(x), static_cast<double>(y) };
}

std::pair<double, double> WpWindowing::Inputs::InputManager::GetMouseScroll() const
{
	return m_scrollData;
}

bool WpWindowing::Inputs::InputManager::IsGamepadSubsystemAvailable() const
{
	return m_gamepadSubsystemAvailable;
}

bool WpWindowing::Inputs::InputManager::IsGamepadConnected() const
{
	return !m_gamepads.empty();
}

uint32_t WpWindowing::Inputs::InputManager::GetGamepadCount() const
{
	return static_cast<uint32_t>(m_gamepads.size());
}

std::vector<uint32_t> WpWindowing::Inputs::InputManager::GetConnectedGamepads() const
{
	std::vector<uint32_t> ids;
	ids.reserve(m_gamepads.size());

	for (const auto& [id, gamepad] : m_gamepads)
	{
		(void)gamepad;
		ids.push_back(id);
	}

	return ids;
}

WpWindowing::Inputs::Gamepad* WpWindowing::Inputs::InputManager::GetGamepad(uint32_t p_id)
{
	const auto gamepad = m_gamepads.find(p_id);
	return gamepad != m_gamepads.end() ? gamepad->second.get() : nullptr;
}

const WpWindowing::Inputs::Gamepad* WpWindowing::Inputs::InputManager::GetGamepad(uint32_t p_id) const
{
	const auto gamepad = m_gamepads.find(p_id);
	return gamepad != m_gamepads.end() ? gamepad->second.get() : nullptr;
}

WpWindowing::Inputs::Gamepad* WpWindowing::Inputs::InputManager::GetActiveGamepad()
{
	return GetGamepad(m_activeGamepadID);
}

const WpWindowing::Inputs::Gamepad* WpWindowing::Inputs::InputManager::GetActiveGamepad() const
{
	return GetGamepad(m_activeGamepadID);
}

void WpWindowing::Inputs::InputManager::SetActiveGamepad(uint32_t p_id)
{
	if (GetGamepad(p_id))
		m_activeGamepadID = p_id;
}

const std::string& WpWindowing::Inputs::InputManager::GetGamepadName() const
{
	const Gamepad* gamepad = GetActiveGamepad();
	return gamepad ? gamepad->GetName() : kNoGamepadName;
}

bool WpWindowing::Inputs::InputManager::GetGamepadButtonState(EGamepadButton p_button) const
{
	const Gamepad* gamepad = GetActiveGamepad();
	return gamepad ? gamepad->GetButtonState(p_button) : false;
}

bool WpWindowing::Inputs::InputManager::IsGamepadButtonPressed(EGamepadButton p_button) const
{
	const Gamepad* gamepad = GetActiveGamepad();
	return gamepad ? gamepad->IsButtonPressed(p_button) : false;
}

bool WpWindowing::Inputs::InputManager::IsGamepadButtonReleased(EGamepadButton p_button) const
{
	const Gamepad* gamepad = GetActiveGamepad();
	return gamepad ? gamepad->IsButtonReleased(p_button) : false;
}

float WpWindowing::Inputs::InputManager::GetGamepadAxisValue(EGamepadAxis p_axis) const
{
	const Gamepad* gamepad = GetActiveGamepad();
	return gamepad ? gamepad->GetAxisValue(p_axis) : 0.0f;
}

bool WpWindowing::Inputs::InputManager::SetGamepadVibration(float p_lowFrequency, float p_highFrequency, uint32_t p_durationMs) const
{
	const Gamepad* gamepad = GetActiveGamepad();
	return gamepad ? gamepad->SetVibration(p_lowFrequency, p_highFrequency, p_durationMs) : false;
}

const std::string& WpWindowing::Inputs::InputManager::GetLastGamepadError() const
{
	return m_lastGamepadError;
}

uint32_t WpWindowing::Inputs::InputManager::GetTouchDeviceCount() const
{
	if (!m_touchDevicesQueried)
	{
		m_touchDeviceCount = CountTouchDevices();
		m_touchDevicesQueried = true;
	}

	return m_touchDeviceCount;
}

bool WpWindowing::Inputs::InputManager::IsTouchAvailable() const
{
	return GetTouchDeviceCount() > 0;
}

uint32_t WpWindowing::Inputs::InputManager::GetActiveTouchCount() const
{
	return static_cast<uint32_t>(m_activeTouches.size());
}

std::vector<WpWindowing::Inputs::TouchFinger> WpWindowing::Inputs::InputManager::GetActiveTouches() const
{
	std::vector<TouchFinger> touches;
	touches.reserve(m_activeTouches.size());

	for (const auto& [id, finger] : m_activeTouches)
	{
		(void)id;
		touches.push_back(finger);
	}

	return touches;
}

std::optional<WpWindowing::Inputs::TouchFinger> WpWindowing::Inputs::InputManager::GetTouch(uint64_t p_fingerId) const
{
	const auto it = m_activeTouches.find(p_fingerId);
	return it == m_activeTouches.end() ? std::nullopt : std::optional<TouchFinger>(it->second);
}

bool WpWindowing::Inputs::InputManager::IsFingerPressed(uint64_t p_fingerId) const
{
	return m_fingersPressed.find(p_fingerId) != m_fingersPressed.end();
}

bool WpWindowing::Inputs::InputManager::IsFingerReleased(uint64_t p_fingerId) const
{
	return m_fingersReleased.find(p_fingerId) != m_fingersReleased.end();
}

void WpWindowing::Inputs::InputManager::ClearEvents()
{
	m_keyPressed.clear();
	m_keyReleased.clear();

	m_mouseButtonPressed.clear();
	m_mouseButtonReleased.clear();

	m_scrollData = { 0.0, 0.0 };

	/* Only the transitions go away: a finger can stay on the surface for
	 * many frames, so m_activeTouches is kept (see OnTouchReleased) */
	m_fingersPressed.clear();
	m_fingersReleased.clear();

	for (auto& [id, gamepad] : m_gamepads)
	{
		(void)id;
		gamepad->ClearFrameState();
	}

	FrameClearedEvent.Invoke();
}

void WpWindowing::Inputs::InputManager::OnKeyPressed(int p_key)
{
	m_keyPressed.insert(static_cast<EKey>(p_key));
}

void WpWindowing::Inputs::InputManager::OnKeyReleased(int p_key)
{
	m_keyReleased.insert(static_cast<EKey>(p_key));
}

void WpWindowing::Inputs::InputManager::OnMouseButtonPressed(int p_button)
{
	m_mouseButtonPressed.insert(static_cast<EMouseButton>(p_button));
}

void WpWindowing::Inputs::InputManager::OnMouseButtonReleased(int p_button)
{
	m_mouseButtonReleased.insert(static_cast<EMouseButton>(p_button));
}

void WpWindowing::Inputs::InputManager::OnMouseScroll(double p_xOffset, double p_yOffset)
{
	m_scrollData.first += p_xOffset;
	m_scrollData.second += p_yOffset;
}

void WpWindowing::Inputs::InputManager::OnGamepadConnected(uint32_t p_id)
{
	if (m_gamepads.contains(p_id))
		return;

	SDL_Gamepad* handle = SDL_OpenGamepad(p_id);
	if (!handle)
	{
		m_lastGamepadError = SDL_GetError();
		return;
	}

	const char* name = SDL_GetGamepadName(handle);
	m_gamepads[p_id] = std::make_unique<Gamepad>(p_id, handle, name ? name : std::string{});
	m_lastGamepadError.clear();

	/* The first controller becomes the one the single-gamepad API reads; the
	 * game (or the editor) can pick another one with SetActiveGamepad */
	if (m_activeGamepadID == 0 || !GetGamepad(m_activeGamepadID))
		m_activeGamepadID = p_id;
}

void WpWindowing::Inputs::InputManager::OnGamepadDisconnected(uint32_t p_id)
{
	if (m_gamepads.erase(p_id) == 0)
		return;

	if (m_activeGamepadID == p_id)
	{
		/* Fall back to any controller that is still plugged in (the map is
		 * unordered, so which one is picked does not matter: it is a default) */
		m_activeGamepadID = m_gamepads.empty() ? 0 : m_gamepads.begin()->first;
	}
}

void WpWindowing::Inputs::InputManager::OnGamepadButton(uint32_t p_id, int p_button, bool p_down)
{
	Gamepad* gamepad = GetGamepad(p_id);
	if (!gamepad)
		return;

	const auto button = static_cast<EGamepadButton>(p_button);

	if (p_down)
		gamepad->NotifyButtonPressed(button);
	else
		gamepad->NotifyButtonReleased(button);
}

void WpWindowing::Inputs::InputManager::OnTouchDown(const TouchFinger& p_finger)
{
	/* A finger event proves that a touch device exists: refresh the count so a
	 * device that appeared after startup (or was not enumerated yet) counts */
	m_touchDeviceCount = CountTouchDevices();
	m_touchDevicesQueried = true;

	m_activeTouches[p_finger.fingerId] = p_finger;
	m_fingersPressed.insert(p_finger.fingerId);
}

void WpWindowing::Inputs::InputManager::OnTouchMotion(const TouchFinger& p_finger)
{
	/* Motion for a finger the manager does not know (a down event that was not
	 * processed, or an event from another window) only updates nothing: a
	 * finger exists here because OnTouchDown saw it */
	const auto it = m_activeTouches.find(p_finger.fingerId);
	if (it == m_activeTouches.end())
		return;

	it->second = p_finger;
}

void WpWindowing::Inputs::InputManager::OnTouchReleased(const TouchFinger& p_finger)
{
	/* Canceled counts as released: from the gameplay point of view the finger is
	 * gone. The id is only reported as released if it was actually tracked */
	if (m_activeTouches.erase(p_finger.fingerId) > 0)
		m_fingersReleased.insert(p_finger.fingerId);
}
