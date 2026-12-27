/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <imgui.h>

#include <WpTools/Utils/EnumMapper.h>
#include <WpUI/Widgets/Buttons/ButtonArrow.h>

template <>
struct WpTools::Utils::MappingFor<WpUI::Settings::EDirection, ImGuiDir>
{
	using enum ImGuiDir;
	using EnumType = WpUI::Settings::EDirection;
	using type = std::tuple<
		EnumValuePair<EnumType::NONE, ImGuiDir_None>,
		EnumValuePair<EnumType::LEFT, ImGuiDir_Left>,
		EnumValuePair<EnumType::RIGHT, ImGuiDir_Right>,
		EnumValuePair<EnumType::UP, ImGuiDir_Up>,
		EnumValuePair<EnumType::DOWN, ImGuiDir_Down>
	>;
};

WpUI::Widgets::Buttons::ButtonArrow::ButtonArrow(Settings::EDirection p_direction) :
	direction(p_direction)
{
}

void WpUI::Widgets::Buttons::ButtonArrow::_Draw_Impl()
{
	if (ImGui::ArrowButton(m_widgetID.c_str(), WpTools::Utils::ToValueImpl<Settings::EDirection, ImGuiDir>(direction)))
	{
		ClickedEvent.Invoke();
	}
}
