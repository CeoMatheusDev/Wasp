/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include "WpUI/Plugins/IPlugin.h"
#include "WpUI/Internal/WidgetContainer.h"
#include "WpUI/Widgets/Menu/MenuList.h"
#include "WpUI/Widgets/Menu/MenuItem.h"

namespace WpUI::Plugins
{
	/**
	* A simple plugin that will show a contextual menu on right click
	* You can add widgets to a contextual menu
	*/
	class ContextualMenu : public IPlugin, public Internal::WidgetContainer
	{
	public:
		/**
		* Execute the plugin
		* @param p_context
		*/
		void Execute(EPluginExecutionContext p_context);

		/**
		* Force close the contextual menu
		*/
		void Close();
	};
}
