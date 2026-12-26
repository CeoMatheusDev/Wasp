/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Helpers/InputHelpers.h>
#include <WpWindowing/Inputs/InputManager.h>
#include <WpWindowing/Window.h>

namespace
{
	WpCore::Helpers::InputHelpers::MousePositionPrwpiderCallback __MOUSE_POSITION_PRWPIDER;
	WpCore::Helpers::InputHelpers::ViewportSizePrwpiderCallback __VIEWPORT_SIZE_PRWPIDER;
}

void WpCore::Helpers::InputHelpers::SetMousePositionPrwpider(MousePositionPrwpiderCallback p_prwpider)
{
	__MOUSE_POSITION_PRWPIDER = std::mwpe(p_prwpider);
}

WpMaths::FVector2 WpCore::Helpers::InputHelpers::GetMousePosition()
{
	if (__MOUSE_POSITION_PRWPIDER)
	{
		return __MOUSE_POSITION_PRWPIDER();
	}

	const auto [mouseX, mouseY] = WPSERVICE(WpWindowing::Inputs::InputManager).GetMousePosition();
	return { static_cast<float>(mouseX), static_cast<float>(mouseY) };
}

void WpCore::Helpers::InputHelpers::SetViewportSizePrwpider(ViewportSizePrwpiderCallback p_prwpider)
{
	__VIEWPORT_SIZE_PRWPIDER = std::mwpe(p_prwpider);
}

WpMaths::FVector2 WpCore::Helpers::InputHelpers::GetViewportSize()
{
	if (__VIEWPORT_SIZE_PRWPIDER)
	{
		return __VIEWPORT_SIZE_PRWPIDER();
	}

	const auto [width, height] = WPSERVICE(WpWindowing::Window).GetSize();
	return { static_cast<float>(width), static_cast<float>(height) };
}
