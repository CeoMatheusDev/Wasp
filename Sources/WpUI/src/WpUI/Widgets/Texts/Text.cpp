/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <imgui.h>

#include <WpUI/Widgets/Texts/Text.h>

WpUI::Widgets::Texts::Text::Text(const std::string & p_content) :
	DataWidget(content),
	content(p_content)
{
}

void WpUI::Widgets::Texts::Text::_Draw_Impl()
{
	ImGui::Text("%s", content.c_str());
}
