/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <imgui.h>

#include <WpUI/Widgets/Texts/TextWrapped.h>

WpUI::Widgets::Texts::TextWrapped::TextWrapped(const std::string & p_content) :
	Text(p_content)
{
}

void WpUI::Widgets::Texts::TextWrapped::_Draw_Impl()
{
	ImGui::TextWrapped("%s", content.c_str());
}
