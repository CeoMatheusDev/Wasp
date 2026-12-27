/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace WpCore::Plugins
{
	/**
	* Everything the host knows about a plugin library.
	*
	* The strings are copies of the plugin descriptor, so the info stays valid even when the
	* library is closed (which happens when a plugin is unloaded).
	*/
	struct PluginInfo
	{
		/** Name declared by the plugin (Unique in a plugin folder) */
		std::string name;

		/** Version declared by the plugin */
		std::string version;

		/** Author declared by the plugin */
		std::string author;

		/** Description declared by the plugin */
		std::string description;

		/** Path of the library the plugin comes from */
		std::filesystem::path path;

		/** Version of the plugin ABI the plugin was built against */
		uint32_t apiVersion = 0;
	};
}
