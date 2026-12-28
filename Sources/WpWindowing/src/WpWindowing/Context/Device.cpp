/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpWindowing/Context/Device.h"

#include <stdexcept>

#include <SDL3/SDL.h>

#include "WpWindowing/Window.h"

WpTools::Eventing::Event<WpWindowing::Context::EDeviceError, std::string> WpWindowing::Context::Device::ErrorEvent;

namespace
{
	SDL_SystemCursor ToSdlCursor(WpWindowing::Cursor::ECursorShape p_shape)
	{
		switch (p_shape)
		{
		case WpWindowing::Cursor::ECursorShape::IBEAM:		return SDL_SYSTEM_CURSOR_TEXT;
		case WpWindowing::Cursor::ECursorShape::CROSSHAIR:	return SDL_SYSTEM_CURSOR_CROSSHAIR;
		case WpWindowing::Cursor::ECursorShape::HAND:		return SDL_SYSTEM_CURSOR_POINTER;
		case WpWindowing::Cursor::ECursorShape::HRESIZE:	return SDL_SYSTEM_CURSOR_EW_RESIZE;
		case WpWindowing::Cursor::ECursorShape::VRESIZE:	return SDL_SYSTEM_CURSOR_NS_RESIZE;
		case WpWindowing::Cursor::ECursorShape::ARROW:
		default:											return SDL_SYSTEM_CURSOR_DEFAULT;
		}
	}
}

WpWindowing::Context::Device::Device(const Settings::DeviceSettings& p_deviceSettings) :
	m_debugProfile(p_deviceSettings.debugProfile)
{
	if (SDL_Init(SDL_INIT_VIDEO) == false)
	{
		ErrorEvent.Invoke(EDeviceError::NOT_INITIALIZED, SDL_GetError());
		throw std::runtime_error(std::string{ "Failed to initialize SDL3: " } + SDL_GetError());
	}

	/* Controllers are optional: a failure here must not take the editor down.
	 * The subsystem also queues the GAMEPAD_ADDED events of the controllers
	 * that are already plugged in, which PollEvents() dispatches later (so no
	 * event is lost when nobody is listening yet). */
	m_isGamepadSubsystemAlive = SDL_InitSubSystem(SDL_INIT_GAMEPAD) == true;

	CreateCursors();
	m_isAlive = true;
}

WpWindowing::Context::Device::~Device()
{
	if (m_isAlive)
	{
		DestroyCursors();
		SDL_Quit();
	}
}

std::pair<int16_t, int16_t> WpWindowing::Context::Device::GetMonitorSize() const
{
	const SDL_DisplayID displayID = SDL_GetPrimaryDisplay();
	const SDL_DisplayMode* mode = displayID ? SDL_GetCurrentDisplayMode(displayID) : nullptr;

	if (!mode)
		return { 0, 0 };

	return std::pair<int16_t, int16_t>(static_cast<int16_t>(mode->w), static_cast<int16_t>(mode->h));
}

std::array<int, 4> WpWindowing::Context::Device::GetWorkAreaSize() const
{
	std::array<int, 4> workArea{ 0, 0, 0, 0 };

	const SDL_DisplayID displayID = SDL_GetPrimaryDisplay();
	SDL_Rect usableBounds;
	if (displayID && SDL_GetDisplayUsableBounds(displayID, &usableBounds))
	{
		workArea = { usableBounds.x, usableBounds.y, usableBounds.w, usableBounds.h };
	}

	return workArea;
}

SDL_Cursor* WpWindowing::Context::Device::GetCursorInstance(Cursor::ECursorShape p_cursorShape) const
{
	const auto it = m_cursors.find(p_cursorShape);
	return it != m_cursors.end() ? it->second : nullptr;
}

bool WpWindowing::Context::Device::HasVsync() const
{
	return m_vsync;
}

bool WpWindowing::Context::Device::IsGamepadSubsystemAvailable() const
{
	return m_isGamepadSubsystemAlive;
}

void WpWindowing::Context::Device::SetVsync(bool p_value)
{
	// Vulkan has no swap interval: the flag is read by the rendering driver
	// when (re)creating the swapchain presentation mode.
	m_vsync = p_value;
}

void WpWindowing::Context::Device::SetEventPreprocessCallback(EventPreprocessCallback p_callback)
{
	m_eventPreprocessCallback = std::move(p_callback);
}

void WpWindowing::Context::Device::PollEvents()
{
	SDL_Event event;
	while (SDL_PollEvent(&event))
	{
		if (m_eventPreprocessCallback && m_eventPreprocessCallback(event))
			continue;

		switch (event.type)
		{
		case SDL_EVENT_QUIT:
		{
			for (auto& [id, window] : m_windows)
			{
				if (window)
					window->SetShouldClose(true);
			}
			break;
		}
		case SDL_EVENT_GAMEPAD_ADDED:
			GamepadConnectedEvent.Invoke(static_cast<uint32_t>(event.gdevice.which));
			break;
		case SDL_EVENT_GAMEPAD_REMOVED:
			GamepadDisconnectedEvent.Invoke(static_cast<uint32_t>(event.gdevice.which));
			break;
		case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
		case SDL_EVENT_GAMEPAD_BUTTON_UP:
			GamepadButtonEvent.Invoke(
				static_cast<uint32_t>(event.gbutton.which),
				static_cast<int>(event.gbutton.button),
				event.gbutton.down
			);
			break;
		default:
		{
			/* SDL_Event is a union. Read windowID from the member that matches
			 * the event type instead of interpreting every event as a window
			 * event (joystick, audio and other device events have different
			 * payloads even when their first fields have similar layouts). */
			SDL_WindowID windowID = 0;
			if (event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST)
			{
				windowID = event.window.windowID;
			}
			else
			{
				switch (event.type)
				{
				case SDL_EVENT_KEY_DOWN:
				case SDL_EVENT_KEY_UP:
					windowID = event.key.windowID;
					break;
				case SDL_EVENT_MOUSE_MOTION:
					windowID = event.motion.windowID;
					break;
				case SDL_EVENT_MOUSE_BUTTON_DOWN:
				case SDL_EVENT_MOUSE_BUTTON_UP:
					windowID = event.button.windowID;
					break;
				case SDL_EVENT_MOUSE_WHEEL:
					windowID = event.wheel.windowID;
					break;
				case SDL_EVENT_DROP_FILE:
					windowID = event.drop.windowID;
					break;
				/* Touch is per window as well: without this the event never reaches
				 * Window::HandleSdlEvent (its windowID lives in another union member) */
				case SDL_EVENT_FINGER_DOWN:
				case SDL_EVENT_FINGER_MOTION:
				case SDL_EVENT_FINGER_UP:
				case SDL_EVENT_FINGER_CANCELED:
					windowID = event.tfinger.windowID;
					break;
				default:
					break;
				}
			}

			if (windowID != 0)
			{
				if (auto it = m_windows.find(windowID); it != m_windows.end() && it->second)
					it->second->HandleSdlEvent(event);
			}
			break;
		}
		}
	}
}

float WpWindowing::Context::Device::GetElapsedTime() const
{
	return static_cast<float>(SDL_GetTicksNS()) / 1000000000.0f;
}

void WpWindowing::Context::Device::RegisterWindow(Window& p_window)
{
	if (SDL_Window* sdlWindow = p_window.GetSdlWindow())
	{
		m_windows[SDL_GetWindowID(sdlWindow)] = &p_window;
	}
}

void WpWindowing::Context::Device::UnregisterWindow(Window& p_window)
{
	if (SDL_Window* sdlWindow = p_window.GetSdlWindow())
	{
		m_windows.erase(SDL_GetWindowID(sdlWindow));
	}
}

void WpWindowing::Context::Device::CreateCursors()
{
	m_cursors[Cursor::ECursorShape::ARROW]	= SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::ARROW));
	m_cursors[Cursor::ECursorShape::IBEAM]	= SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::IBEAM));
	m_cursors[Cursor::ECursorShape::CROSSHAIR] = SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::CROSSHAIR));
	m_cursors[Cursor::ECursorShape::HAND]		= SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::HAND));
	m_cursors[Cursor::ECursorShape::HRESIZE]	= SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::HRESIZE));
	m_cursors[Cursor::ECursorShape::VRESIZE]	= SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::VRESIZE));
}

void WpWindowing::Context::Device::DestroyCursors()
{
	for (auto& [shape, cursor] : m_cursors)
	{
		if (cursor)
			SDL_DestroyCursor(cursor);
	}
	m_cursors.clear();
}
