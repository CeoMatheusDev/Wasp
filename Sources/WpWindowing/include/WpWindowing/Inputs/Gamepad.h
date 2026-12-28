/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>
#include <unordered_set>

#include <WpWindowing/Inputs/EGamepadAxis.h>
#include <WpWindowing/Inputs/EGamepadButton.h>

struct SDL_Gamepad;

namespace WpWindowing::Inputs
{
	/**
	* A gamepad opened by the InputManager.
	* @note Gamepads are SDL device resources, not window resources: they keep
	* working while the window is unfocused, and they are hot-plugged (see
	* InputManager::GetGamepadCount).
	*
	* Buttons report three states, like the keyboard: the current state
	* (GetButtonState) and the transitions that happened during the frame
	* (IsButtonPressed / IsButtonReleased). The transitions are cleared by
	* InputManager::ClearEvents, which is the engine's end-of-frame hook.
	*
	* SDL types are kept out of this header on purpose (only the SDL_Gamepad
	* handle is forward declared), like the rest of WpWindowing.
	*/
	class Gamepad
	{
	public:
		/**
		* Creates a gamepad wrapper around an already opened SDL_Gamepad handle
		* @param p_id (Instance id reported by SDL)
		* @param p_handle (SDL_Gamepad handle, owned by this instance)
		* @param p_name (Device name reported by SDL)
		*/
		Gamepad(uint32_t p_id, SDL_Gamepad* p_handle, std::string p_name);

		/**
		* Closes the SDL_Gamepad handle
		*/
		~Gamepad();

		Gamepad(const Gamepad&) = delete;
		Gamepad& operator=(const Gamepad&) = delete;
		Gamepad(Gamepad&&) = delete;
		Gamepad& operator=(Gamepad&&) = delete;

		/**
		* Returns the SDL instance id of this gamepad (Stable while it stays plugged)
		*/
		uint32_t GetID() const;

		/**
		* Returns the device name reported by SDL (e.g. "Xbox Wireless Controller")
		*/
		const std::string& GetName() const;

		/**
		* Returns true while the SDL_Gamepad handle is open
		*/
		bool IsConnected() const;

		/**
		* Returns true if this controller physically has the given button
		* (Face buttons and paddles differ between controllers)
		* @param p_button
		*/
		bool HasButton(EGamepadButton p_button) const;

		/**
		* Returns true if this controller physically has the given axis
		* @param p_axis
		*/
		bool HasAxis(EGamepadAxis p_axis) const;

		/**
		* Returns the current state of the given button
		* @param p_button
		*/
		bool GetButtonState(EGamepadButton p_button) const;

		/**
		* Returns true if the given button was pressed during the current frame
		* @param p_button
		*/
		bool IsButtonPressed(EGamepadButton p_button) const;

		/**
		* Returns true if the given button was released during the current frame
		* @param p_button
		*/
		bool IsButtonReleased(EGamepadButton p_button) const;

		/**
		* Returns the value of the given axis: -1..1 for sticks and 0..1 for triggers
		* @note Returns 0 when the controller has no such axis, so bindings never
		* depend on the physical layout of the connected device.
		* @param p_axis
		*/
		float GetAxisValue(EGamepadAxis p_axis) const;

		/**
		* Rumbles the controller (No-op on controllers without rumble)
		* @param p_lowFrequency (0..1)
		* @param p_highFrequency (0..1)
		* @param p_durationMs
		* @return true if the controller accepted the request
		*/
		bool SetVibration(float p_lowFrequency, float p_highFrequency, uint32_t p_durationMs) const;

		/**
		* Normalizes an SDL axis value (-32768..32767) into -1..1
		* @note Public static so the device layer reports the same scale
		* @param p_rawValue
		*/
		static float NormalizeAxisValue(int16_t p_rawValue);

		/* Frame state, fed by the InputManager while dispatching device events */

		/**
		* Records a button press of the current frame
		* @param p_button
		*/
		void NotifyButtonPressed(EGamepadButton p_button);

		/**
		* Records a button release of the current frame
		* @param p_button
		*/
		void NotifyButtonReleased(EGamepadButton p_button);

		/**
		* Forgets the button transitions of the current frame
		*/
		void ClearFrameState();

	private:
		uint32_t m_id;
		SDL_Gamepad* m_handle;
		std::string m_name;
		std::unordered_set<EGamepadButton> m_pressed;
		std::unordered_set<EGamepadButton> m_released;
	};
}
