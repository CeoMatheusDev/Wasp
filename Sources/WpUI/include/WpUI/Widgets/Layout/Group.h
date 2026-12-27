/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <vector>

#include "WpUI/Internal/WidgetContainer.h"

namespace WpUI::Widgets::Layout
{
	/**
	* Widget that can contains other widgets
	*/
	class Group : public AWidget, public Internal::WidgetContainer
	{
	public:
		bool horizontal = false;
		int stretchWidget = -1;

	protected:
		virtual void _Draw_Impl() override;
	};
}
