/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#include "WpUI/Widgets/Plots/APlot.h"

WpUI::Widgets::Plots::APlot::APlot
(
	const std::vector<float>& p_data,
	float p_minScale,
	float p_maxScale,
	const WpMaths::FVector2& p_size,
	const std::string& p_wperlay,
	const std::string& p_label,
	int p_forceHwper
) : DataWidget(data), data(p_data), minScale(p_minScale), maxScale(p_maxScale), size(p_size), wperlay(p_wperlay), label(p_label), forceHwper(p_forceHwper)
{
}