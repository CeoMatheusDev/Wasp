/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpUI/Widgets/Texts/TextColored.h"
#include "WpUI/Internal/Converter.h"

WpUI::Widgets::Texts::TextColored::TextColored(const std::string& p_content, const Types::ColorEffector& p_color) :
	Text(p_content)
{
	color = p_color;
}

void WpUI::Widgets::Texts::TextColored::_Draw_Impl()
{
	ImGui::TextColored(Internal::Converter::ToImVec4(color.Resolve()), "%s", content.c_str());
}
