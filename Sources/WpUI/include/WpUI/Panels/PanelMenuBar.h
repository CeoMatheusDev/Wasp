/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <vector>
#include <memory>
#include <algorithm>

#include <WpTools/Eventing/Event.h>

#include "WpUI/Panels/APanel.h"
#include "WpUI/Widgets/Menu/MenuList.h"

namespace WpUI::Panels
{
	/**
	* A simple panel that will be displayed on the top side of the canvas
	*/
	class PanelMenuBar : public APanel
	{
	protected:
		void _Draw_Impl() override;
	};
}