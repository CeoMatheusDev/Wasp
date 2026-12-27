/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <imgui.h>
#include <imgui_internal.h>

#include "WpUI/Widgets/Buttons/ButtonImage.h"
#include "WpUI/Internal/Converter.h"

WpUI::Widgets::Buttons::ButtonImage::ButtonImage(uint32_t p_textureID, const WpMaths::FVector2 & p_size) :
	textureID{ p_textureID }, size(p_size)
{
}

void WpUI::Widgets::Buttons::ButtonImage::_Draw_Impl()
{
	ImVec4 bg = Internal::Converter::ToImVec4(background.Resolve());
	ImVec4 tn = Internal::Converter::ToImVec4(tint.Resolve());

	// Instead of using disabled directly, as its value can change if some
	// callback is bound to the ClickedEvent.
	const bool isDisabled = disabled;

	if (isDisabled)
	{
		ImGui::BeginDisabled();
	}

	if (ImGui::ImageButtonEx(ImGui::GetID(m_widgetID.c_str()), textureID.id, Internal::Converter::ToImVec2(size), ImVec2(0.f, 1.f), ImVec2(1.f, 0.f), bg, tn))
	{
		ClickedEvent.Invoke();
	}

	if (isDisabled)
	{
		ImGui::EndDisabled();
	}
}
