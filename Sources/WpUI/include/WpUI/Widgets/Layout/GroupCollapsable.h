/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <functional>
#include <vector>

#include <WpTools/Eventing/Event.h>

#include "WpUI/Widgets/Layout/Group.h"

namespace WpUI::Widgets::Layout
{
	/**
	* Widget that can contains other widgets and is collapsable
	*/
	class GroupCollapsable : public Group
	{
	public:
		/**
		* Represents a clickable icon button drawn inside the collapsable header
		*/
		struct HeaderAction
		{
			uint32_t textureID;
			std::function<void()> callback;
		};

		/**
		* Constructor
		* @param p_name
		*/
		GroupCollapsable(const std::string& p_name = "");

	protected:
		virtual void _Draw_Impl() override;

	public:
		std::string name;
		bool closable = false;
		bool opened = true;
		bool reorderable = false;
		bool canMoveUp = true;
		bool canMoveDown = true;
		std::vector<HeaderAction> actions;
		WpTools::Eventing::Event<> CloseEvent;
		WpTools::Eventing::Event<> OpenEvent;
		WpTools::Eventing::Event<> MoveUpEvent;
		WpTools::Eventing::Event<> MoveDownEvent;
	};
}