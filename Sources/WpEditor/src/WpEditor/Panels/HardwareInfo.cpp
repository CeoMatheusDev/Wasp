/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Panels/HardwareInfo.h>

using namespace WpUI::Panels;
using namespace WpUI::Widgets;

WpEditor::Panels::HardwareInfo::HardwareInfo
(
	const std::string& p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings
) :
	PanelWindow(p_title, p_opened, p_windowSettings)
{
	auto& driver = *EDITOR_CONTEXT(driver);

	// Display some static information about the graphics driver
	CreateWidget<WpUI::Widgets::Texts::Text>("Vendor: " + std::string(driver.GetVendor()));
	CreateWidget<WpUI::Widgets::Texts::Text>("Hardware: " + std::string(driver.GetHardware()));
	CreateWidget<WpUI::Widgets::Texts::Text>("Vulkan Version: " + std::string(driver.GetVersion()));
	CreateWidget<WpUI::Widgets::Texts::Text>("Shading Language: " + std::string(driver.GetShadingLanguageVersion()));
}
