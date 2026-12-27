/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <WpCore/Plugins/PluginApi.h>
#include <WpCore/Plugins/PluginInfo.h>

namespace WpTools::Utils
{
	class DynamicLibrary;
}

namespace WpCore::Plugins
{
	class IPlugin;
	class PluginContext;

	/**
	* State of a plugin known by the PluginManager
	*/
	enum class EPluginState
	{
		/** The library was found and validated, but the plugin is not loaded */
		DISCOVERED = 0,

		/** The plugin is loaded and receives OnUpdate calls */
		LOADED,

		/** The library could not be used (See PluginEntry::error) */
		FAILED
	};

	/**
	* Returns the display name of a plugin state
	* @param p_state
	*/
	const char* GetPluginStateName(EPluginState p_state);

	/**
	* A snapshot of a plugin known by the PluginManager (Safe to copy and to display)
	*/
	struct PluginEntry
	{
		/** Information declared by the plugin */
		PluginInfo info;

		/** Current state of the plugin */
		EPluginState state = EPluginState::DISCOVERED;

		/** Reason of the failure, when state is FAILED */
		std::string error;
	};

	/**
	* Discover, load and unload plugin libraries.
	*
	* The manager scans a folder for shared libraries, reads the descriptor exported by each of
	* them (which validates the plugin API version), and keeps track of the ones that are loaded.
	* Loading and unloading can happen at any time at runtime, which is what the editor plugin
	* manager relies on.
	*
	* @note The manager is not tied to the editor: a game can create its own manager with the same
	* plugin folder to get the same plugins.
	*/
	class PluginManager
	{
	public:
		/**
		* Creates a plugin manager
		* @param p_pluginDirectory Folder scanned for plugin libraries
		*/
		explicit PluginManager(const std::filesystem::path& p_pluginDirectory = {});

		/**
		* Destructor. Unloads every loaded plugin
		*/
		~PluginManager();

		PluginManager(const PluginManager&) = delete;
		PluginManager& operator=(const PluginManager&) = delete;

		PluginManager(PluginManager&&) = delete;
		PluginManager& operator=(PluginManager&&) = delete;

		/**
		* Defines the folder scanned for plugin libraries
		* @note Already discovered plugins are kept, use Discover() to rescan
		* @param p_directory
		*/
		void SetPluginDirectory(const std::filesystem::path& p_directory);

		/**
		* Returns the folder scanned for plugin libraries
		*/
		const std::filesystem::path& GetPluginDirectory() const;

		/**
		* Defines the engine version handed to plugins (Defaults to the build version of WaspEngine)
		* @param p_version
		*/
		void SetEngineVersion(std::string p_version);

		/**
		* Returns the engine version handed to plugins
		*/
		const std::string& GetEngineVersion() const;

		/**
		* Scans the plugin folder again.
		*
		* Loaded plugins are kept untouched; every other entry is rebuilt from what is currently on
		* disk. Libraries that are not Wasp plugins are ignored.
		* @return The number of plugins found
		*/
		std::size_t Discover();

		/**
		* Load a discovered plugin
		* @param p_name
		* @return True if the plugin is loaded (Also true when it already was)
		*/
		bool Load(const std::string& p_name);

		/**
		* Unload a loaded plugin
		* @param p_name
		* @return True if the plugin got unloaded
		*/
		bool Unload(const std::string& p_name);

		/**
		* Unload then load a plugin (Useful to apply a change without restarting the editor)
		* @param p_name
		*/
		bool Reload(const std::string& p_name);

		/**
		* Unload every loaded plugin
		*/
		void UnloadAll();

		/**
		* Forward the frame to every loaded plugin
		* @param p_deltaTime
		*/
		void Update(float p_deltaTime);

		/**
		* Returns true if the given plugin is loaded
		* @param p_name
		*/
		bool IsLoaded(const std::string& p_name) const;

		/**
		* Returns the state of the given plugin (DISCOVERED when the plugin is unknown)
		* @param p_name
		*/
		EPluginState GetState(const std::string& p_name) const;

		/**
		* Returns the failure reason of the given plugin (Empty when it did not fail)
		* @param p_name
		*/
		std::string GetError(const std::string& p_name) const;

		/**
		* Returns a copy of every known plugin
		*/
		std::vector<PluginEntry> GetPlugins() const;

		/**
		* Returns a copy of the given plugin, or an empty optional when it is unknown
		* @param p_name
		*/
		std::optional<PluginEntry> GetPlugin(const std::string& p_name) const;

		/**
		* Returns the amount of known plugins
		*/
		std::size_t GetPluginCount() const;

		/**
		* Returns the amount of loaded plugins
		*/
		std::size_t GetLoadedPluginCount() const;

	private:
		/**
		* Result of the descriptor read of a library
		*/
		enum class EDescriptorResult
		{
			/** The library is a compatible Wasp plugin */
			PLUGIN = 0,

			/** The library does not export the plugin entry point, it is not a Wasp plugin */
			NOT_A_PLUGIN,

			/** The library looks like a Wasp plugin but cannot be used */
			INVALID
		};

		/**
		* A plugin known by the manager, with its runtime state
		*/
		struct PluginRecord
		{
			PluginEntry entry;
			std::unique_ptr<WpTools::Utils::DynamicLibrary> library;
			PluginDescriptor descriptor{};
			IPlugin* instance = nullptr;
		};

		/**
		* Read the descriptor of a library without keeping it open
		* @param p_path
		* @param p_info Filled with the plugin information when the result is PLUGIN or INVALID
		* @param p_error Filled with the reason of the failure when the result is INVALID
		*/
		EDescriptorResult ReadDescriptor(const std::filesystem::path& p_path, PluginInfo& p_info, std::string& p_error) const;

		/**
		* Open the library of a record and read its descriptor
		*/
		bool OpenLibrary(PluginRecord& p_record);

		/**
		* Release the instance and the library of a record (Its state is left untouched)
		*/
		void ReleasePlugin(PluginRecord& p_record);

		PluginRecord* FindRecord(const std::string& p_name);
		const PluginRecord* FindRecord(const std::string& p_name) const;

		/**
		* Returns true if the given path is a library of the current platform
		*/
		static bool IsLibraryFile(const std::filesystem::path& p_path);

	private:
		std::filesystem::path m_pluginDirectory;
		std::string m_engineVersion;
		std::vector<PluginRecord> m_plugins;
	};
}
