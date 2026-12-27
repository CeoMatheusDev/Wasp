/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Helpers/InputHelpers.h>
#include <WpWindowing/Inputs/InputManager.h>
#include <WpWindowing/Window.h>

namespace
{
	WpCore::Helpers::InputHelpers::MousePositionProviderCallback __MOUSE_POSITION_PROVIDER;
	WpCore::Helpers::InputHelpers::ViewportSizeProviderCallback __VIEWPORT_SIZE_PROVIDER;
}

void WpCore::Helpers::InputHelpers::SetMousePositionProvider(MousePositionProviderCallback p_provider)
{
	__MOUSE_POSITION_PROVIDER = std::move(p_provider);
}

WpMaths::FVector2 WpCore::Helpers::InputHelpers::GetMousePosition()
{
	if (__MOUSE_POSITION_PROVIDER)
	{
		return __MOUSE_POSITION_PROVIDER();
	}

	const auto [mouseX, mouseY] = WPSERVICE(WpWindowing::Inputs::InputManager).GetMousePosition();
	return { static_cast<float>(mouseX), static_cast<float>(mouseY) };
}

void WpCore::Helpers::InputHelpers::SetViewportSizeProvider(ViewportSizeProviderCallback p_provider)
{
	__VIEWPORT_SIZE_PROVIDER = std::move(p_provider);
}

WpMaths::FVector2 WpCore::Helpers::InputHelpers::GetViewportSize()
{
	if (__VIEWPORT_SIZE_PROVIDER)
	{
		return __VIEWPORT_SIZE_PROVIDER();
	}

	const auto [width, height] = WPSERVICE(WpWindowing::Window).GetSize();
	return { static_cast<float>(width), static_cast<float>(height) };
}
