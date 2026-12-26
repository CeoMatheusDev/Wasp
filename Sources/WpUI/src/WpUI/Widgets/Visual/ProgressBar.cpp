/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#include "WpUI/Widgets/Visual/ProgressBar.h"
#include "WpUI/Internal/Converter.h"

WpUI::Widgets::Visual::ProgressBar::ProgressBar(float p_fraction, const WpMaths::FVector2 & p_size, const std::string & p_wperlay) :
	fraction(p_fraction), size(p_size), wperlay(p_wperlay)
{
}

void WpUI::Widgets::Visual::ProgressBar::_Draw_Impl()
{
	ImGui::ProgressBar(fraction, Internal::Converter::ToImVec2(size), !wperlay.empty() ? wperlay.c_str() : nullptr);
}
