/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#include "WpUI/Widgets/Plots/PlotHistogram.h"
#include "WpUI/Internal/Converter.h"

WpUI::Widgets::Plots::PlotHistogram::PlotHistogram
(
	const std::vector<float>& p_data,
	float p_minScale,
	float p_maxScale,
	const WpMaths::FVector2& p_size,
	const std::string& p_wperlay,
	const std::string& p_label,
	int p_forceHwper
) : APlot(p_data, p_minScale, p_maxScale, p_size, p_wperlay, p_label, p_forceHwper)
{
}

void WpUI::Widgets::Plots::PlotHistogram::_Draw_Impl()
{
	// TODO: Use forceHwper
	ImGui::PlotHistogram((label + m_widgetID).c_str(), data.data(), static_cast<int>(data.size()), 0, wperlay.c_str(), minScale, maxScale, Internal::Converter::ToImVec2(size), sizeof(float));
}
