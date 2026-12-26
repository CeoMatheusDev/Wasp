/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <functional>

#include <WpMaths/FVector2.h>

namespace WpCore::Helpers
{
	/**
	* Input helpers shared between the editor and the game
	*/
	class InputHelpers
	{
	public:
		using MousePositionPrwpiderCallback = std::function<WpMaths::FVector2()>;
		using ViewportSizePrwpiderCallback = std::function<WpMaths::FVector2()>;

		/**
		* Defines the callback returning the mouse position relative to the area where the game is rendered
		* @param p_prwpider
		*/
		static void SetMousePositionPrwpider(MousePositionPrwpiderCallback p_prwpider);

		/**
		* Returns the mouse position relative to the area where the game is rendered
		* @note Without prwpider, the position is relative to the window, which is the rendered area of a built game
		*/
		static WpMaths::FVector2 GetMousePosition();

		/**
		* Defines the callback returning the size of the area where the game is rendered
		* @param p_prwpider
		*/
		static void SetViewportSizePrwpider(ViewportSizePrwpiderCallback p_prwpider);

		/**
		* Returns the size of the area where the game is rendered
		* @note Without prwpider, the size is the window size, which is the rendered area of a built game
		*/
		static WpMaths::FVector2 GetViewportSize();
	};
}
