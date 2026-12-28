/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

namespace WpWindowing::Inputs
{
	/**
	* A finger on a touch surface (screen or trackpad)
	* @note The position is normalized to the window (0..1 on both axes), which
	* is how SDL reports touch: unlike the mouse there is no pixel coordinate,
	* so a UI has to multiply by the window/framebuffer size to get pixels.
	* @note fingerId is stable while the finger stays on the surface; when it
	* leaves, the same id can be reused for a later touch.
	*/
	struct TouchFinger
	{
		/** Identifier of the finger, valid until it is lifted */
		uint64_t fingerId = 0;
		/** Touch device that reported the finger */
		uint64_t touchId = 0;
		/** Horizontal position inside the window (0..1, left to right) */
		float x = 0.0f;
		/** Vertical position inside the window (0..1, top to bottom) */
		float y = 0.0f;
		/** Horizontal movement since the previous event (normalized) */
		float dx = 0.0f;
		/** Vertical movement since the previous event (normalized) */
		float dy = 0.0f;
		/** Pressure (0..1; 1 for devices that do not report it) */
		float pressure = 1.0f;
	};
}
