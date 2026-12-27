/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <SDL3/SDL.h>

#include "WpWindowing/Inputs/InputManager.h"
#include "WpWindowing/Inputs/KeyMapping.h"

WpWindowing::Inputs::InputManager::InputManager(Window& p_window) :
	m_window(p_window),
	m_scrollData{ 0.0, 0.0 }
{
	m_keyPressedListener = m_window.KeyPressedEvent.AddListener(std::bind(&InputManager::OnKeyPressed, this, std::placeholders::_1));
	m_keyReleasedListener = m_window.KeyReleasedEvent.AddListener(std::bind(&InputManager::OnKeyReleased, this, std::placeholders::_1));
	m_mouseButtonPressedListener = m_window.MouseButtonPressedEvent.AddListener(std::bind(&InputManager::OnMouseButtonPressed, this, std::placeholders::_1));
	m_mouseButtonReleasedListener = m_window.MouseButtonReleasedEvent.AddListener(std::bind(&InputManager::OnMouseButtonReleased, this, std::placeholders::_1));
	m_mouseScrollListener = m_window.MouseScrollEvent.AddListener(std::bind(&InputManager::OnMouseScroll, this, std::placeholders::_1, std::placeholders::_2));
}

WpWindowing::Inputs::InputManager::~InputManager()
{
	m_window.KeyPressedEvent.RemoveListener(m_keyPressedListener);
	m_window.KeyReleasedEvent.RemoveListener(m_keyReleasedListener);
	m_window.MouseButtonPressedEvent.RemoveListener(m_mouseButtonPressedListener);
	m_window.MouseButtonReleasedEvent.RemoveListener(m_mouseButtonReleasedListener);
	m_window.MouseScrollEvent.RemoveListener(m_mouseScrollListener);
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

void WpWindowing::Inputs::InputManager::ClearEvents()
{
	m_keyPressed.clear();
	m_keyReleased.clear();

	m_mouseButtonPressed.clear();
	m_mouseButtonReleased.clear();

	m_scrollData = { 0.0, 0.0 };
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
