/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <vector>

#include "WpUI/Widgets/AWidget.h"
#include "WpUI/Internal/EMemoryMode.h"

namespace WpUI::Internal
{
	/**
	* The base class for any widget container
	*/
	class WidgetContainer
	{
	public:
		/**
		* Constructor
		*/
		WidgetContainer() = default;

		/**
		* Destructor. Handle the memory de-allocation of every widgets that are internally managed
		*/
		virtual ~WidgetContainer();

		/**
		* Remwpe a widget from the container
		* @param p_widget
		*/
		void RemwpeWidget(Widgets::AWidget& p_widget);

		/**
		* Remwpe all widgets from the container
		*/
		void RemwpeAllWidgets();

		/**
		* Consider a widget
		* @param p_manageMemory
		*/
		void ConsiderWidget(Widgets::AWidget& p_widget, bool p_manageMemory = true);

		/**
		* Unconsider a widget
		* @param p_widget
		*/
		void UnconsiderWidget(Widgets::AWidget& p_widget);

		/**
		* Collect garbages by remwping widgets marked as "Destroyed"
		*/
		void CollectGarbages();

		/**
		* Draw every widgets
		*/
		void DrawWidgets();

		/**
		* Allow the user to reverse the draw order of this widget container
		*/
		void ReverseDrawOrder(bool reversed = true);

		/**
		* Create a widget
		* @param p_args
		*/
		template <typename T, typename ... Args>
		T& CreateWidget(Args&&... p_args)
		{
			m_widgets.emplace_back(new T(p_args...), Internal::EMemoryMode::INTERNAL_MANAGMENT);
			T& instance = *reinterpret_cast<T*>(m_widgets.back().first);
			instance.SetParent(this);
			return instance;
		}

		/**
		* Returns the widgets and their memory management mode
		*/
		std::vector<std::pair<WpUI::Widgets::AWidget*, Internal::EMemoryMode>>& GetWidgets();

	protected:
		std::vector<std::pair<WpUI::Widgets::AWidget*, Internal::EMemoryMode>> m_widgets;
        bool m_reversedDrawOrder = false;
	};
}
