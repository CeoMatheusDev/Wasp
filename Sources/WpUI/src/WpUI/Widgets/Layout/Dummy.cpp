/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpUI/Widgets/Layout/Dummy.h"
#include "WpUI/Internal/Converter.h"

WpUI::Widgets::Layout::Dummy::Dummy(const WpMaths::FVector2& p_size) : size(p_size)
{
}

void WpUI::Widgets::Layout::Dummy::_Draw_Impl()
{
	ImGui::Dummy(Internal::Converter::ToImVec2(size));
}
