/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>

#include <SDL3/SDL.h>

#include "WpWindowing/Inputs/Gamepad.h"

namespace
{
	SDL_GamepadButton ToSdlButton(WpWindowing::Inputs::EGamepadButton p_button)
	{
		return static_cast<SDL_GamepadButton>(static_cast<int>(p_button));
	}

	SDL_GamepadAxis ToSdlAxis(WpWindowing::Inputs::EGamepadAxis p_axis)
	{
		return static_cast<SDL_GamepadAxis>(static_cast<int>(p_axis));
	}

	Uint16 ToRumbleIntensity(float p_intensity)
	{
		const float clamped = std::clamp(p_intensity, 0.0f, 1.0f);
		return static_cast<Uint16>(clamped * 65535.0f);
	}
}

WpWindowing::Inputs::Gamepad::Gamepad(uint32_t p_id, SDL_Gamepad* p_handle, std::string p_name) :
	m_id(p_id),
	m_handle(p_handle),
	m_name(std::move(p_name))
{
}

WpWindowing::Inputs::Gamepad::~Gamepad()
{
	if (m_handle)
	{
		SDL_CloseGamepad(m_handle);
		m_handle = nullptr;
	}
}

uint32_t WpWindowing::Inputs::Gamepad::GetID() const
{
	return m_id;
}

const std::string& WpWindowing::Inputs::Gamepad::GetName() const
{
	return m_name;
}

bool WpWindowing::Inputs::Gamepad::IsConnected() const
{
	return m_handle != nullptr;
}

bool WpWindowing::Inputs::Gamepad::HasButton(EGamepadButton p_button) const
{
	if (!m_handle || p_button == EGamepadButton::UNKNOWN || p_button == EGamepadButton::COUNT)
		return false;

	return SDL_GamepadHasButton(m_handle, ToSdlButton(p_button));
}

bool WpWindowing::Inputs::Gamepad::HasAxis(EGamepadAxis p_axis) const
{
	if (!m_handle || p_axis == EGamepadAxis::UNKNOWN || p_axis == EGamepadAxis::COUNT)
		return false;

	return SDL_GamepadHasAxis(m_handle, ToSdlAxis(p_axis));
}

bool WpWindowing::Inputs::Gamepad::GetButtonState(EGamepadButton p_button) const
{
	if (!HasButton(p_button))
		return false;

	return SDL_GetGamepadButton(m_handle, ToSdlButton(p_button));
}

bool WpWindowing::Inputs::Gamepad::IsButtonPressed(EGamepadButton p_button) const
{
	return m_pressed.contains(p_button);
}

bool WpWindowing::Inputs::Gamepad::IsButtonReleased(EGamepadButton p_button) const
{
	return m_released.contains(p_button);
}

float WpWindowing::Inputs::Gamepad::GetAxisValue(EGamepadAxis p_axis) const
{
	if (!HasAxis(p_axis))
		return 0.0f;

	return NormalizeAxisValue(SDL_GetGamepadAxis(m_handle, ToSdlAxis(p_axis)));
}

bool WpWindowing::Inputs::Gamepad::SetVibration(float p_lowFrequency, float p_highFrequency, uint32_t p_durationMs) const
{
	if (!m_handle)
		return false;

	return SDL_RumbleGamepad(m_handle, ToRumbleIntensity(p_lowFrequency), ToRumbleIntensity(p_highFrequency), p_durationMs);
}

float WpWindowing::Inputs::Gamepad::NormalizeAxisValue(int16_t p_rawValue)
{
	/* SDL reports axes as Sint16: the negative half of the range has one more
	 * value than the positive one, so each side is scaled by its own limit to
	 * keep the center exactly at 0 (a symmetric division would drift it). */
	return p_rawValue < 0 ?
		static_cast<float>(p_rawValue) / 32768.0f :
		static_cast<float>(p_rawValue) / 32767.0f;
}

void WpWindowing::Inputs::Gamepad::NotifyButtonPressed(EGamepadButton p_button)
{
	m_pressed.insert(p_button);
}

void WpWindowing::Inputs::Gamepad::NotifyButtonReleased(EGamepadButton p_button)
{
	m_released.insert(p_button);
}

void WpWindowing::Inputs::Gamepad::ClearFrameState()
{
	m_pressed.clear();
	m_released.clear();
}
