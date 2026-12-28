/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <WpTools/Eventing/Event.h>

#include <WpWindowing/Inputs/EGamepadAxis.h>
#include <WpWindowing/Inputs/EGamepadButton.h>
#include <WpWindowing/Inputs/EMouseButton.h>
#include <WpWindowing/Inputs/EMouseButtonState.h>
#include <WpWindowing/Inputs/EKey.h>
#include <WpWindowing/Inputs/EKeyState.h>
#include <WpWindowing/Inputs/Gamepad.h>
#include <WpWindowing/Inputs/TouchFinger.h>
#include <WpWindowing/Window.h>

namespace WpWindowing::Inputs
{
	/**
	* Handles inputs (Mouse, keyboard and gamepads)
	* @note Keyboard and mouse events are per window; gamepads are device
	* resources, so they are opened here and stay usable while the window is
	* unfocused (see Gamepad).
	*
	* Touch follows the SDL model: finger ids are stable while the finger
	* stays on the surface, positions are normalized to the window, and SDL
	* only routes a touch to a window when it happens over that window.
	*
	* Frame model: transitions (IsKeyPressed, IsGamepadButtonPressed, ...) are
	* collected while the device pumps events and are forgotten when
	* ClearEvents() runs, which is the engine's end-of-frame hook. ClearEvents
	* also invokes FrameClearedEvent, used by InputActionMap to capture the
	* action states of the frame that just ended.
	*/
	class InputManager
	{
	public:
		/**
		* Invoked at the end of ClearEvents(), once the frame transitions are gone
		*/
		WpTools::Eventing::Event<> FrameClearedEvent;

		/**
		* Create the window
		* @param p_window
		*/
		InputManager(Window& p_window);

		/**
		* Destroy the input manager by removing listeners on the window and closing
		* every opened gamepad
		*/
		~InputManager();

		/**
		* Return the current state of the given key
		* @param p_key
		*/
		EKeyState GetKeyState(EKey p_key) const;

		/**
		* Return the current state of the given mouse button
		* @param p_button
		*/
		EMouseButtonState GetMouseButtonState(EMouseButton p_button) const;

		/**
		* Return true if the given key has been pressed during the frame
		* @param p_key
		*/
		bool IsKeyPressed(EKey p_key) const;

		/**
		* Return true if the given key has been released during the frame
		* @param p_key
		*/
		bool IsKeyReleased(EKey p_key) const;

		/**
		* Return true if the given mouse button has been pressed during the frame
		* @param p_button
		*/
		bool IsMouseButtonPressed(EMouseButton p_button) const;

		/**
		* Return true if the given mouse button has been released during the frame
		* @param p_button
		*/
		bool IsMouseButtonReleased(EMouseButton p_button) const;

		/**
		* Return the current mouse position relative to the window
		*/
		std::pair<double, double> GetMousePosition() const;

		/**
		* Returns the scroll data for the current frame
		*/
		std::pair<double, double> GetMouseScroll() const;

		/**
		* Returns true when SDL's gamepad subsystem is initialized, which is what
		* allows controllers to be discovered and hot-plugged
		*/
		bool IsGamepadSubsystemAvailable() const;

		/**
		* Returns true if at least one gamepad is open
		*/
		bool IsGamepadConnected() const;

		/**
		* Returns the amount of open gamepads
		*/
		uint32_t GetGamepadCount() const;

		/**
		* Returns the id of every open gamepad (In connection order is not
		* guaranteed: use the active gamepad, or an explicit id, to address one)
		*/
		std::vector<uint32_t> GetConnectedGamepads() const;

		/**
		* Returns the gamepad with the given id, or nullptr if it is not connected
		* @param p_id
		*/
		Gamepad* GetGamepad(uint32_t p_id);

		/**
		* Returns the gamepad with the given id, or nullptr if it is not connected
		* @param p_id
		*/
		const Gamepad* GetGamepad(uint32_t p_id) const;

		/**
		* Returns the gamepad used by the single-gamepad API (keyboard-style
		* queries such as GetGamepadButtonState), or nullptr if none is connected
		*/
		Gamepad* GetActiveGamepad();

		/**
		* Returns the gamepad used by the single-gamepad API, or nullptr if none
		* is connected
		*/
		const Gamepad* GetActiveGamepad() const;

		/**
		* Chooses which gamepad the single-gamepad API reads (Ignored when the id
		* is not connected; the first controller becomes active on hot-plug)
		* @param p_id
		*/
		void SetActiveGamepad(uint32_t p_id);

		/**
		* Returns the name of the active gamepad (Empty when none is connected)
		*/
		const std::string& GetGamepadName() const;

		/**
		* Returns the current state of a button of the active gamepad
		* @param p_button
		*/
		bool GetGamepadButtonState(EGamepadButton p_button) const;

		/**
		* Returns true if a button of the active gamepad was pressed during the frame
		* @param p_button
		*/
		bool IsGamepadButtonPressed(EGamepadButton p_button) const;

		/**
		* Returns true if a button of the active gamepad was released during the frame
		* @param p_button
		*/
		bool IsGamepadButtonReleased(EGamepadButton p_button) const;

		/**
		* Returns the value of an axis of the active gamepad (-1..1 sticks, 0..1
		* triggers; 0 when no gamepad is connected)
		* @param p_axis
		*/
		float GetGamepadAxisValue(EGamepadAxis p_axis) const;

		/**
		* Rumbles the active gamepad (No-op when none is connected)
		* @param p_lowFrequency (0..1)
		* @param p_highFrequency (0..1)
		* @param p_durationMs
		*/
		bool SetGamepadVibration(float p_lowFrequency, float p_highFrequency, uint32_t p_durationMs) const;

		/**
		* Returns the SDL error of the last gamepad operation that failed
		* (Empty when every operation succeeded)
		*/
		const std::string& GetLastGamepadError() const;

		/**
		* Returns true when at least one touch device is available
		* @note Queried from SDL when the input manager is created and refreshed
		* whenever a finger event arrives, so hot-plugged devices are picked up
		*/
		bool IsTouchAvailable() const;

		/**
		* Returns the number of touch devices (0 when the platform has none)
		*/
		uint32_t GetTouchDeviceCount() const;

		/**
		* Returns the number of fingers currently touching the window
		*/
		uint32_t GetActiveTouchCount() const;

		/**
		* Returns every finger currently touching the window
		*/
		std::vector<TouchFinger> GetActiveTouches() const;

		/**
		* Returns the state of a finger, if it is touching the window
		* @param p_fingerId
		*/
		std::optional<TouchFinger> GetTouch(uint64_t p_fingerId) const;

		/**
		* Returns true if the given finger started touching the window this frame
		* @param p_fingerId
		*/
		bool IsFingerPressed(uint64_t p_fingerId) const;

		/**
		* Returns true if the given finger stopped touching the window this frame
		* (lifted or canceled)
		* @param p_fingerId
		*/
		bool IsFingerReleased(uint64_t p_fingerId) const;

		/**
		* Clear any event occured
		* @note Should be called at the end of every game tick
		*/
		void ClearEvents();

	private:
		void OnKeyPressed(int p_key);
		void OnKeyReleased(int p_key);
		void OnMouseButtonPressed(int p_button);
		void OnMouseButtonReleased(int p_button);
		void OnMouseScroll(double p_xOffset, double p_yOffset);
		void OnGamepadConnected(uint32_t p_id);
		void OnGamepadDisconnected(uint32_t p_id);
		void OnGamepadButton(uint32_t p_id, int p_button, bool p_down);
		void OnTouchDown(const TouchFinger& p_finger);
		void OnTouchMotion(const TouchFinger& p_finger);
		void OnTouchReleased(const TouchFinger& p_finger);

	private:
		Window& m_window;

		WpTools::Eventing::ListenerID m_keyPressedListener;
		WpTools::Eventing::ListenerID m_keyReleasedListener;
		WpTools::Eventing::ListenerID m_mouseButtonPressedListener;
		WpTools::Eventing::ListenerID m_mouseButtonReleasedListener;
		WpTools::Eventing::ListenerID m_mouseScrollListener;
		WpTools::Eventing::ListenerID m_gamepadConnectedListener;
		WpTools::Eventing::ListenerID m_gamepadDisconnectedListener;
		WpTools::Eventing::ListenerID m_gamepadButtonListener;
		WpTools::Eventing::ListenerID m_touchDownListener;
		WpTools::Eventing::ListenerID m_touchMotionListener;
		WpTools::Eventing::ListenerID m_touchUpListener;
		WpTools::Eventing::ListenerID m_touchCanceledListener;

		std::unordered_set<EKey> m_keyPressed;
		std::unordered_set<EKey> m_keyReleased;

		std::unordered_set<EMouseButton> m_mouseButtonPressed;
		std::unordered_set<EMouseButton> m_mouseButtonReleased;

		std::pair<double, double> m_scrollData;

		/* Fingers on the surface right now, by finger id */
		std::unordered_map<uint64_t, TouchFinger> m_activeTouches;
		std::unordered_set<uint64_t> m_fingersPressed;
		std::unordered_set<uint64_t> m_fingersReleased;
		/* Refreshed on creation and on every finger event (hot-plug) */
		mutable uint32_t m_touchDeviceCount = 0;
		mutable bool m_touchDevicesQueried = false;

		std::unordered_map<uint32_t, std::unique_ptr<Gamepad>> m_gamepads;
		uint32_t m_activeGamepadID = 0;
		bool m_gamepadSubsystemAvailable = false;
		std::string m_lastGamepadError;
	};
}
