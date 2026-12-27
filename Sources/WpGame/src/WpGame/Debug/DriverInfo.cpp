/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#ifdef _DEBUG

#include "WpGame/Debug/DriverInfo.h"

WpGame::Debug::DriverInfo::DriverInfo(WpRendering::Context::Driver& p_driver, WpWindowing::Window& p_window) : m_window(p_window)
{
	m_defaultHorizontalAlignment = WpUI::Settings::EHorizontalAlignment::RIGHT;
	m_defaultVerticalAlignment = WpUI::Settings::EVerticalAlignment::BOTTOM;
	m_defaultPosition.x = static_cast<float>(p_window.GetSize().first) - 10.f;
	m_defaultPosition.y = static_cast<float>(p_window.GetSize().second) - 10.f;

	const std::string vendor(p_driver.GetVendor());
	const std::string hardware(p_driver.GetHardware());
	const std::string version(p_driver.GetVersion());
	const std::string shadingVersion(p_driver.GetShadingLanguageVersion());

	CreateWidget<WpUI::Widgets::Texts::TextColored>("Vendor: "	+ vendor, WpUI::Types::Color::Yellow);
	CreateWidget<WpUI::Widgets::Texts::TextColored>("Hardware: " + hardware, WpUI::Types::Color::Yellow);
	CreateWidget<WpUI::Widgets::Texts::TextColored>("Vulkan Version: " + version, WpUI::Types::Color::Yellow);
	CreateWidget<WpUI::Widgets::Texts::TextColored>("Shading Language: " + shadingVersion, WpUI::Types::Color::Yellow);
}

void WpGame::Debug::DriverInfo::Update() {
    SetPosition({ static_cast<float>(m_window.GetSize().first) - 10.f, static_cast<float>(m_window.GetSize().second) - 10.f });
    SetAlignment(WpUI::Settings::EHorizontalAlignment::RIGHT, WpUI::Settings::EVerticalAlignment::BOTTOM);
}

#endif
