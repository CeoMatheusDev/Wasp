/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

namespace WpCore::Plugins
{
	class PluginContext;

	/**
	* Base class of every Wasp plugin.
	*
	* A plugin is an independent feature module shipped as a shared library (`.so`, `.dll`...).
	* The host (editor or game) discovers the libraries of the plugin folder, and calls the
	* lifecycle of the instances created by the plugin descriptor:
	*
	* - OnLoad is called right after the instance is created. It receives the PluginContext, which
	*   exposes the plugin info, the engine version, and the services published by the host.
	* - OnUpdate is called once per frame while the plugin is loaded.
	* - OnUnload is called before the instance is destroyed, and before the library is closed.
	*   Every service the plugin registered (editor tools, host services...) has to be released here.
	*
	* @note Plugins are C++ code loaded into the host process: they must be built with the same
	* compiler, the same standard library and the same build configuration as the engine.
	*/
	class IPlugin
	{
	public:
		virtual ~IPlugin() = default;

		/**
		* Called when the plugin gets loaded
		* @param p_context Services offered by the host
		*/
		virtual void OnLoad(PluginContext& p_context) { static_cast<void>(p_context); }

		/**
		* Called right before the plugin gets unloaded
		*/
		virtual void OnUnload() {}

		/**
		* Called once per frame while the plugin is loaded
		* @param p_deltaTime
		*/
		virtual void OnUpdate(float p_deltaTime) { static_cast<void>(p_deltaTime); }
	};
}
