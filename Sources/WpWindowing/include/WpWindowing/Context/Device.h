/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <unordered_map>
#include <array>
#include <functional>

#include <WpTools/Eventing/Event.h>

#include "WpWindowing/Context/EDeviceError.h"
#include "WpWindowing/Settings/DeviceSettings.h"
#include "WpWindowing/Cursor/ECursorShape.h"

struct SDL_Window;
struct SDL_Cursor;
union SDL_Event;
typedef uint32_t SDL_WindowID;

namespace WpWindowing
{
	class Window;
}

namespace WpWindowing::Context
{
	/**
	* The Device represents the windowing context. It is necessary to create a device
	* to create a window.
	* @note Backed by SDL3: initializing the device calls SDL_Init(SDL_INIT_VIDEO)
	* and PollEvents() pumps the SDL event queue, dispatching events to windows.
	* The gamepad subsystem is initialized as well (SDL_INIT_GAMEPAD), and its
	* events are exposed here instead of on a window: gamepads are device
	* resources that keep working while the window is unfocused.
	*/
	class Device
	{
	public:
		/**
		* Bind a listener to this event to receive device errors
		*/
		static WpTools::Eventing::Event<EDeviceError, std::string> ErrorEvent;

		/**
		* Invoked with the instance id of a gamepad that was connected (including
		* the ones already plugged in when the device was created)
		*/
		WpTools::Eventing::Event<uint32_t> GamepadConnectedEvent;

		/**
		* Invoked with the instance id of a gamepad that was disconnected
		*/
		WpTools::Eventing::Event<uint32_t> GamepadDisconnectedEvent;

		/**
		* Invoked with (instance id, gamepad button, is down) on button transitions
		*/
		WpTools::Eventing::Event<uint32_t, int, bool> GamepadButtonEvent;

		/**
		* The constructor of the device will take care about SDL initialization
		*/
		Device(const Settings::DeviceSettings& p_deviceSettings);

		/**
		* The destructor of the device will take care about SDL destruction
		*/
		~Device();

		/**
		* Return the size, in pixels, of the primary monitor
		*/
		std::pair<int16_t, int16_t> GetMonitorSize() const;

		/**
		* Return the size, in pixels, of the work area of the primary monitor
		*/
		std::array<int, 4> GetWorkAreaSize() const;

		/**
		* Return an instance of SDL_Cursor corresponding to the given shape
		* @param p_cursorShape
		*/
		SDL_Cursor* GetCursorInstance(Cursor::ECursorShape p_cursorShape) const;

		/**
		* Return true if the vsync is currently enabled
		* @note With Vulkan there is no per-context swap interval: the flag is
		* stored here and consumed by the rendering driver, which selects the
		* swapchain present mode (VK_PRESENT_MODE_FIFO_KHR when enabled,
		* VK_PRESENT_MODE_IMMEDIATE_KHR otherwise).
		*/
		bool HasVsync() const;

		/**
		* Returns true if the gamepad subsystem could be initialized
		* @note Controllers are optional: when SDL cannot start that subsystem the
		* engine keeps running with keyboard and mouse only, and every gamepad
		* query reports "no controller connected"
		*/
		bool IsGamepadSubsystemAvailable() const;

		/**
		* Enable or disable the vsync
		* @param p_value (True to enable vsync)
		*/
		void SetVsync(bool p_value);

		/**
		* Pump the SDL event queue and dispatch events to created windows
		* @note Should be called every frame
		*/
		void PollEvents();

		/**
		* Sets a callback invoked with every SDL event before it is
		* dispatched to windows. Returning true consumes the event
		* (it is not dispatched further). Used by the UI layer to
		* forward events to ImGui (ImGui_ImplSDL3_ProcessEvent).
		* @param p_callback (nullptr to clear)
		*/
		using EventPreprocessCallback = std::function<bool(const SDL_Event&)>;
		void SetEventPreprocessCallback(EventPreprocessCallback p_callback);

		/**
		* Returns the elapsed time since the device startup
		*/
		float GetElapsedTime() const;

		/**
		* Register a window so PollEvents() can dispatch SDL events to it
		* @note Called by the Window constructor. Not meant for application code.
		*/
		void RegisterWindow(Window& p_window);

		/**
		* Unregister a window
		* @note Called by the Window destructor. Not meant for application code.
		*/
		void UnregisterWindow(Window& p_window);

	private:
		void CreateCursors();
		void DestroyCursors();

	private:
		bool m_vsync = true;
		bool m_isAlive = false;
		bool m_isGamepadSubsystemAlive = false;
		bool m_debugProfile = false;
		std::unordered_map<Cursor::ECursorShape, SDL_Cursor*> m_cursors;
		std::unordered_map<SDL_WindowID, Window*> m_windows;
		EventPreprocessCallback m_eventPreprocessCallback;
	};
}
