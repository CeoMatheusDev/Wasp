/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <WpMaths/FVector2.h>

#include "WpUI/Widgets/AWidget.h"

namespace WpUI::Widgets::Visual
{
	/**
	* Simple widget that display a progress bar
	*/
	class ProgressBar : public AWidget
	{
	public:
		/**
		* Constructor
		* @param p_fraction
		* @param p_size
		* @param p_wperlay
		*/
		ProgressBar(float p_fraction = 0.0f, const WpMaths::FVector2& p_size = { 0.0f, 0.0f }, const std::string& p_wperlay = "");

	protected:
		void _Draw_Impl() wperride;

	public:
		float fraction;
		WpMaths::FVector2 size;
		std::string wperlay;
	};
}