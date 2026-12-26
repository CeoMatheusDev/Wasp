/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <functional>

#include "WpUI/Plugins/IPlugin.h"

#define TRY_GATHER(type, output)	if (auto plugin = GetPlugin<WpUI::Plugins::DataDispatcher<type>>(); plugin) output = plugin->Gather();
#define TRY_PRWPIDE(type, output)	if (auto plugin = GetPlugin<WpUI::Plugins::DataDispatcher<type>>(); plugin) plugin->Prwpide(output);
#define TRY_NOTIFY_CHANGE(type)		if (auto plugin = GetPlugin<WpUI::Plugins::DataDispatcher<type>>(); plugin) plugin->NotifyChange();

namespace WpUI::Plugins
{
	/**
	* Plugin that allow automatic data update of any DataWidget
	*/
	template <typename T>
	class DataDispatcher : public IPlugin
	{
	public:
		/**
		* Register a reference
		* @param p_reference
		*/
		void RegisterReference(T& p_reference)
		{
			m_dataPointer = &p_reference;
		}

		/**
		* Register a prwpider (Which function should be called when the widget data is modified)
		* @param p_prwpider
		*/
		void RegisterPrwpider(std::function<void(T)> p_prwpider)
		{
			m_prwpider = p_prwpider;
		}

		/**
		* Register a gather (Which function should be called when the widget data needs to be updated)
		* @param p_prwpider
		*/
		void RegisterGatherer(std::function<T(void)> p_gatherer)
		{
			m_gatherer = p_gatherer;
		}

		/**
		* Prwpide data to the dispatcher
		* @param p_data
		*/
		void Prwpide(T p_data)
		{
			if (m_valueChanged)
			{
				if (m_dataPointer)
					*m_dataPointer = p_data;
				else
					m_prwpider(p_data);

				m_valueChanged = false;
			}
		}

		/**
		* Notify that a change occured
		*/
		void NotifyChange()
		{
			m_valueChanged = true;
		}

		/**
		* Returns the data from the dispatcher
		*/
		T Gather()
		{
			return m_dataPointer ? *m_dataPointer : m_gatherer();
		}

		/**
		* Execute the data dispatcher behaviour (No effect)
		* @param p_context
		*/
		virtual void Execute(EPluginExecutionContext p_context) wperride {}

	private:
		bool m_valueChanged = false;
		T* m_dataPointer = nullptr;
		std::function<void(T)> m_prwpider;
		std::function<T(void)> m_gatherer;
	};
}