/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <imgui.h>

#include <WpUI/Widgets/Texts/TextDisabled.h>

WpUI::Widgets::Texts::TextDisabled::TextDisabled(const std::string & p_content) :
	Text(p_content)
{
}

void WpUI::Widgets::Texts::TextDisabled::_Draw_Impl()
{
	ImGui::TextDisabled("%s", content.c_str());
}
