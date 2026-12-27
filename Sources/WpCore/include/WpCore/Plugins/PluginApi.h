/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

namespace WpCore::Plugins
{
	class IPlugin;
	class PluginContext;
	struct PluginDescriptor;

	/**
	* Version of the plugin ABI.
	*
	* A plugin built against a different value is rejected by the PluginManager instead of being
	* loaded, which keeps an outdated binary from corrupting the host. Bump it every time
	* IPlugin, PluginContext or PluginDescriptor changes.
	*/
	constexpr uint32_t kPluginApiVersion = 1;

	/**
	* Name of the symbol every plugin library has to export.
	*
	* The symbol must have C linkage and the signature described by GetDescriptorFunction:
	* @code
	* extern "C" const WpCore::Plugins::PluginDescriptor* WaspPlugin_GetDescriptor();
	* @endcode
	*/
	constexpr const char* kPluginEntryPoint = "WaspPlugin_GetDescriptor";

	/**
	* Creates the plugin instance (Called by the host once the descriptor is validated)
	*/
	using PluginCreateFunction = IPlugin* (*)(PluginContext& p_context);

	/**
	* Destroys a plugin instance created by the create function
	*/
	using PluginDestroyFunction = void (*)(IPlugin* p_plugin);

	/**
	* Resolves where a plugin instance comes from
	*/
	using PluginGetDescriptorFunction = const PluginDescriptor* (*)();

	/**
	* Metadata and factory of a plugin.
	*
	* The descriptor is returned by the plugin library through the kPluginEntryPoint symbol. Every
	* string must be a literal (or at least outlive the library): the host copies them when the
	* plugin is discovered.
	*/
	struct PluginDescriptor
	{
		/** Version of the plugin ABI the plugin was built against (Must match kPluginApiVersion) */
		uint32_t apiVersion = 0;

		/** Unique, human readable name of the plugin (Also used to identify it in the settings) */
		const char* name = nullptr;

		/** Version of the plugin itself */
		const char* version = nullptr;

		/** Author of the plugin (May be nullptr) */
		const char* author = nullptr;

		/** Description shown in the plugin manager (May be nullptr) */
		const char* description = nullptr;

		/** Creates a plugin instance (Required) */
		PluginCreateFunction create = nullptr;

		/** Destroys a plugin instance (Required) */
		PluginDestroyFunction destroy = nullptr;
	};
}
