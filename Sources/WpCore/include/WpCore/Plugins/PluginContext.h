/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <string_view>

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Plugins/PluginInfo.h>

namespace WpCore::Plugins
{
	/**
	* Services offered by the host to a plugin while it is being loaded.
	*
	* The context is only alive during IPlugin::OnLoad. Plugins are expected to keep a reference to
	* the services they need, not to the context itself.
	*/
	class PluginContext
	{
	public:
		/**
		* Creates the context of a plugin
		* @param p_info
		* @param p_engineVersion
		*/
		PluginContext(const PluginInfo& p_info, std::string_view p_engineVersion) :
			m_info(p_info),
			m_engineVersion(p_engineVersion)
		{
		}

		/**
		* Returns the information of the plugin being loaded
		*/
		const PluginInfo& GetInfo() const
		{
			return m_info;
		}

		/**
		* Returns the version of the engine hosting the plugin
		*/
		std::string_view GetEngineVersion() const
		{
			return m_engineVersion;
		}

		/**
		* Returns a service published by the host (The service must exist)
		* @note Editor plugins usually ask for WpEditor::Core::EditorToolRegistry and
		* WpEditor::Core::EditorToolHost to register their IEditorTool implementations
		*/
		template<typename T>
		T& GetService() const
		{
			return Global::ServiceLocator::Get<T>();
		}

		/**
		* Returns a service published by the host, or nullptr when it does not exist
		*/
		template<typename T>
		T* TryGetService() const
		{
			return Global::ServiceLocator::TryGet<T>();
		}

		/**
		* Returns true if the host published the given service
		*/
		template<typename T>
		bool HasService() const
		{
			return Global::ServiceLocator::Has<T>();
		}

		/**
		* Publish a service, making it available to the host and to the other plugins
		* @param p_service
		*/
		template<typename T>
		void ProvideService(T& p_service) const
		{
			Global::ServiceLocator::Provide<T>(p_service);
		}

	private:
		const PluginInfo& m_info;
		std::string_view m_engineVersion;
	};
}
