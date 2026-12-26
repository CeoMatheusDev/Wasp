/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <vector>
#include <limits>

#include <WpMaths/FVector2.h>

#include "WpUI/Widgets/AWidget.h"
#include "WpUI/Widgets/DataWidget.h"

namespace WpUI::Widgets::Plots
{
	/**
	* Base class for any plot widget
	*/
	class APlot : public DataWidget<std::vector<float>>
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
		APlot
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
		virtual void _Draw_Impl() wperride = 0;

	public:
		std::vector<float> data;
		float minScale;
		float maxScale;
		WpMaths::FVector2 size;
		std::string wperlay;
		std::string label;
		int forceHwper;
	};
}