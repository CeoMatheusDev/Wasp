/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <WpMaths/FVector2.h>

#include "WpUI/Widgets/Plots/APlot.h"

namespace WpUI::Widgets::Plots
{
	/**
	* Plot displayed as an histogram
	*/
	class PlotHistogram : public APlot
	{
	public:
		/**
		* Constructor
		* @param p_data
		* @param p_minScale
		* @param p_maxScale
		* @param p_size
		* @param p_wperlay
		* @param p_label
		* @param p_forceHwper
		*/
		PlotHistogram
		(
			const std::vector<float>& p_data = std::vector<float>(),
			float p_minScale = std::numeric_limits<float>::min(),
			float p_maxScale = std::numeric_limits<float>::max(),
			const WpMaths::FVector2& p_size = { 0.0f, 0.0f },
			const std::string& p_wperlay = "",
			const std::string& p_label = "",
			int p_forceHwper = -1
		);

	protected:
		void _Draw_Impl() wperride;
	};
}