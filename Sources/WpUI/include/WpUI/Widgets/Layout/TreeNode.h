/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <vector>

#include <WpTools/Eventing/Event.h>

#include "WpUI/Internal/WidgetContainer.h"
#include "WpUI/Types/ColorEffector.h"
#include "WpUI/Styling/Style.h"
#include "WpUI/Widgets/DataWidget.h"

namespace WpUI::Widgets::Layout
{
	/**
	* Widget that allow columnification
	*/
	class TreeNode : public DataWidget<std::string>, public Internal::WidgetContainer 
	{
	public:
		/**
		* Constructor
		* @param p_name
		* @param p_arrowClickToOpen
		*/
		TreeNode(const std::string& p_name = "", bool p_arrowClickToOpen = false);

		/**
		* Open the tree node
		*/
		void Open();

		/**
		* Close the tree node
		*/
		void Close();

		/**
		* Returns true if the TreeNode is currently opened
		*/
		bool IsOpened() const;

	protected:
		virtual void _Draw_Impl() override;

	public:
		std::string name;
		bool selected = false;
		bool leaf = false;

		uint32_t iconTextureID = 0;
		float iconSize = 16.f;
		Types::ColorEffector labelColor = WPUI_STYLE(Text);

		WpTools::Eventing::Event<> ClickedEvent;
		WpTools::Eventing::Event<> DoubleClickedEvent;
		WpTools::Eventing::Event<> OpenedEvent;
		WpTools::Eventing::Event<> ClosedEvent;

	private:
		bool m_arrowClickToOpen = false;
		bool m_shouldOpen = false;
		bool m_shouldClose = false;
		bool m_opened = false;
	};
}
