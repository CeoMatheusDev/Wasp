/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cstring>
#include <exception>
#include <system_error>
#include <utility>

#include <WpDebug/Logger.h>
#include <WpTools/Utils/DynamicLibrary.h>

#include <WpCore/Plugins/IPlugin.h>
#include <WpCore/Plugins/PluginContext.h>
#include <WpCore/Plugins/PluginManager.h>

#ifndef WASPENGINE_VERSION
#	define WASPENGINE_VERSION "unknown"
#endif

const char* WpCore::Plugins::GetPluginStateName(EPluginState p_state)
{
	switch (p_state)
	{
	case EPluginState::DISCOVERED:
		return "Discovered";

	case EPluginState::LOADED:
		return "Loaded";

	case EPluginState::FAILED:
		return "Failed";
	}

	return "Unknown";
}

WpCore::Plugins::PluginManager::PluginManager(const std::filesystem::path& p_pluginDirectory) :
	m_pluginDirectory(p_pluginDirectory),
	m_engineVersion(WASPENGINE_VERSION)
{
}

WpCore::Plugins::PluginManager::~PluginManager()
{
	UnloadAll();
}

void WpCore::Plugins::PluginManager::SetPluginDirectory(const std::filesystem::path& p_directory)
{
	m_pluginDirectory = p_directory;
}

const std::filesystem::path& WpCore::Plugins::PluginManager::GetPluginDirectory() const
{
	return m_pluginDirectory;
}

void WpCore::Plugins::PluginManager::SetEngineVersion(std::string p_version)
{
	m_engineVersion = std::move(p_version);
}

const std::string& WpCore::Plugins::PluginManager::GetEngineVersion() const
{
	return m_engineVersion;
}

std::size_t WpCore::Plugins::PluginManager::Discover()
{
	/* Loaded plugins are kept as they are: closing their library while they are in use is invalid */
	std::vector<PluginRecord> keptRecords;
	keptRecords.reserve(m_plugins.size());

	for (auto& record : m_plugins)
	{
		if (record.entry.state == EPluginState::LOADED)
		{
			keptRecords.push_back(std::move(record));
		}
	}

	m_plugins = std::move(keptRecords);

	std::error_code directoryError;

	if (m_pluginDirectory.empty() || !std::filesystem::is_directory(m_pluginDirectory, directoryError))
	{
		if (m_pluginDirectory.empty())
		{
			WPLOG_WARNING("Cannot scan plugins: no plugin folder has been defined");
		}
		else
		{
			WPLOG_WARNING("Cannot scan plugins: \"" + m_pluginDirectory.string() + "\" is not a directory");
		}

		return m_plugins.size();
	}

	std::filesystem::directory_iterator iterator(m_pluginDirectory, std::filesystem::directory_options::skip_permission_denied, directoryError);

	while (!directoryError && iterator != std::filesystem::directory_iterator{})
	{
		const std::filesystem::path libraryPath = iterator->path();

		std::error_code fileError;

		if (iterator->is_regular_file(fileError) && !fileError && IsLibraryFile(libraryPath))
		{
			const bool alreadyKnown = std::any_of(m_plugins.begin(), m_plugins.end(), [&libraryPath](const PluginRecord& p_record)
			{
				return p_record.entry.info.path == libraryPath;
			});

			if (!alreadyKnown)
			{
				PluginInfo info;
				std::string error;

				switch (ReadDescriptor(libraryPath, info, error))
				{
				case EDescriptorResult::NOT_A_PLUGIN:
					/* Not every shared library is a Wasp plugin, ignoring this one is expected */
					break;

				case EDescriptorResult::PLUGIN:
				{
					const auto duplicate = std::find_if(m_plugins.begin(), m_plugins.end(), [&info](const PluginRecord& p_record)
					{
						return p_record.entry.info.name == info.name;
					});

					if (duplicate != m_plugins.end())
					{
						WPLOG_WARNING(
							"Plugin \"" + info.name + "\" is already provided by \"" + duplicate->entry.info.path.string() +
							"\", ignoring \"" + libraryPath.string() + "\""
						);
						break;
					}

					PluginRecord record;
					record.entry.info = std::move(info);
					record.entry.state = EPluginState::DISCOVERED;
					m_plugins.push_back(std::move(record));
					break;
				}

				case EDescriptorResult::INVALID:
				{
					if (info.name.empty())
					{
						info.name = libraryPath.stem().string();
					}

					PluginRecord record;
					record.entry.info = std::move(info);
					record.entry.state = EPluginState::FAILED;
					record.entry.error = std::move(error);
					WPLOG_WARNING("Invalid plugin \"" + libraryPath.string() + "\": " + record.entry.error);
					m_plugins.push_back(std::move(record));
					break;
				}
				}
			}
		}

		iterator.increment(directoryError);
	}

	if (directoryError)
	{
		WPLOG_WARNING("Plugin scan of \"" + m_pluginDirectory.string() + "\" stopped: " + directoryError.message());
	}

	WPLOG_INFO(
		"Scanned \"" + m_pluginDirectory.string() + "\": " + std::to_string(m_plugins.size()) + " plugin(s), " +
		std::to_string(GetLoadedPluginCount()) + " loaded"
	);

	return m_plugins.size();
}

bool WpCore::Plugins::PluginManager::Load(const std::string& p_name)
{
	PluginRecord* record = FindRecord(p_name);

	if (!record)
	{
		WPLOG_WARNING("Cannot load plugin \"" + p_name + "\": it is not in the plugin folder");
		return false;
	}

	if (record->entry.state == EPluginState::LOADED)
	{
		return true;
	}

	record->entry.error.clear();

	if (!OpenLibrary(*record))
	{
		record->entry.state = EPluginState::FAILED;
		WPLOG_ERROR("Cannot load plugin \"" + p_name + "\": " + record->entry.error);
		return false;
	}

	PluginContext context{ record->entry.info, m_engineVersion };

	try
	{
		record->instance = record->descriptor.create(context);
	}
	catch (const std::exception& p_exception)
	{
		record->entry.error = std::string{ "The plugin threw while being created: " } + p_exception.what();
	}
	catch (...)
	{
		record->entry.error = "The plugin threw an unknown error while being created";
	}

	if (!record->instance)
	{
		if (record->entry.error.empty())
		{
			record->entry.error = "The plugin factory returned no instance";
		}

		ReleasePlugin(*record);
		record->entry.state = EPluginState::FAILED;
		WPLOG_ERROR("Cannot load plugin \"" + p_name + "\": " + record->entry.error);
		return false;
	}

	try
	{
		record->instance->OnLoad(context);
	}
	catch (const std::exception& p_exception)
	{
		record->entry.error = std::string{ "The plugin threw while being loaded: " } + p_exception.what();
	}
	catch (...)
	{
		record->entry.error = "The plugin threw an unknown error while being loaded";
	}

	if (!record->entry.error.empty())
	{
		/* OnLoad may have registered services before failing: let the plugin release them */
		try
		{
			record->instance->OnUnload();
		}
		catch (...)
		{
			WPLOG_ERROR("Plugin \"" + p_name + "\" threw while being unloaded after a load failure");
		}

		ReleasePlugin(*record);
		record->entry.state = EPluginState::FAILED;
		WPLOG_ERROR("Cannot load plugin \"" + p_name + "\": " + record->entry.error);
		return false;
	}

	record->entry.state = EPluginState::LOADED;

	WPLOG_INFO(
		"Plugin \"" + p_name + "\" " + record->entry.info.version + " loaded from \"" + record->entry.info.path.string() + "\""
	);

	return true;
}

bool WpCore::Plugins::PluginManager::Unload(const std::string& p_name)
{
	PluginRecord* record = FindRecord(p_name);

	if (!record || record->entry.state != EPluginState::LOADED || !record->instance)
	{
		return false;
	}

	try
	{
		record->instance->OnUnload();
	}
	catch (const std::exception& p_exception)
	{
		WPLOG_ERROR("Plugin \"" + p_name + "\" threw while being unloaded: " + p_exception.what());
	}
	catch (...)
	{
		WPLOG_ERROR("Plugin \"" + p_name + "\" threw an unknown error while being unloaded");
	}

	ReleasePlugin(*record);

	record->entry.state = EPluginState::DISCOVERED;
	record->entry.error.clear();

	WPLOG_INFO("Plugin \"" + p_name + "\" unloaded");

	return true;
}

bool WpCore::Plugins::PluginManager::Reload(const std::string& p_name)
{
	if (IsLoaded(p_name) && !Unload(p_name))
	{
		return false;
	}

	return Load(p_name);
}

void WpCore::Plugins::PluginManager::UnloadAll()
{
	/* Unload in reverse order: the last plugin loaded is the first one to go */
	for (auto iterator = m_plugins.rbegin(); iterator != m_plugins.rend(); ++iterator)
	{
		if (iterator->entry.state == EPluginState::LOADED)
		{
			Unload(iterator->entry.info.name);
		}
	}
}

void WpCore::Plugins::PluginManager::Update(float p_deltaTime)
{
	std::vector<std::string> faultyPlugins;

	for (auto& record : m_plugins)
	{
		if (record.entry.state != EPluginState::LOADED || !record.instance)
		{
			continue;
		}

		try
		{
			record.instance->OnUpdate(p_deltaTime);
		}
		catch (const std::exception& p_exception)
		{
			WPLOG_ERROR("Plugin \"" + record.entry.info.name + "\" threw while updating: " + p_exception.what());
			faultyPlugins.push_back(record.entry.info.name);
		}
		catch (...)
		{
			WPLOG_ERROR("Plugin \"" + record.entry.info.name + "\" threw an unknown error while updating");
			faultyPlugins.push_back(record.entry.info.name);
		}
	}

	/* A plugin that throws every frame must not be kept alive */
	for (const auto& name : faultyPlugins)
	{
		if (Unload(name))
		{
			if (auto* record = FindRecord(name))
			{
				record->entry.state = EPluginState::FAILED;
				record->entry.error = "The plugin threw during an update and got unloaded";
			}
		}
	}
}

bool WpCore::Plugins::PluginManager::IsLoaded(const std::string& p_name) const
{
	const PluginRecord* record = FindRecord(p_name);

	return record != nullptr && record->entry.state == EPluginState::LOADED;
}

WpCore::Plugins::EPluginState WpCore::Plugins::PluginManager::GetState(const std::string& p_name) const
{
	const PluginRecord* record = FindRecord(p_name);

	return record != nullptr ? record->entry.state : EPluginState::DISCOVERED;
}

std::string WpCore::Plugins::PluginManager::GetError(const std::string& p_name) const
{
	const PluginRecord* record = FindRecord(p_name);

	return record != nullptr ? record->entry.error : std::string{};
}

std::vector<WpCore::Plugins::PluginEntry> WpCore::Plugins::PluginManager::GetPlugins() const
{
	std::vector<PluginEntry> plugins;
	plugins.reserve(m_plugins.size());

	for (const auto& record : m_plugins)
	{
		plugins.push_back(record.entry);
	}

	return plugins;
}

std::optional<WpCore::Plugins::PluginEntry> WpCore::Plugins::PluginManager::GetPlugin(const std::string& p_name) const
{
	const PluginRecord* record = FindRecord(p_name);

	if (!record)
	{
		return std::nullopt;
	}

	return record->entry;
}

std::size_t WpCore::Plugins::PluginManager::GetPluginCount() const
{
	return m_plugins.size();
}

std::size_t WpCore::Plugins::PluginManager::GetLoadedPluginCount() const
{
	return static_cast<std::size_t>(std::count_if(m_plugins.begin(), m_plugins.end(), [](const PluginRecord& p_record)
	{
		return p_record.entry.state == EPluginState::LOADED;
	}));
}

WpCore::Plugins::PluginManager::EDescriptorResult WpCore::Plugins::PluginManager::ReadDescriptor(
	const std::filesystem::path& p_path,
	PluginInfo& p_info,
	std::string& p_error
) const
{
	WpTools::Utils::DynamicLibrary library;

	if (!library.Open(p_path))
	{
		p_error = library.GetLastError();
		return EDescriptorResult::INVALID;
	}

	auto getDescriptor = library.GetFunction<PluginGetDescriptorFunction>(kPluginEntryPoint);

	if (!getDescriptor)
	{
		return EDescriptorResult::NOT_A_PLUGIN;
	}

	const PluginDescriptor* descriptor = getDescriptor();

	if (!descriptor)
	{
		p_error = "The plugin entry point returned no descriptor";
		return EDescriptorResult::INVALID;
	}

	if (!descriptor->name || std::strlen(descriptor->name) == 0)
	{
		p_error = "The plugin descriptor has no name";
		return EDescriptorResult::INVALID;
	}

	p_info.name = descriptor->name;
	p_info.version = descriptor->version ? descriptor->version : "0.0.0";
	p_info.author = descriptor->author ? descriptor->author : "";
	p_info.description = descriptor->description ? descriptor->description : "";
	p_info.apiVersion = descriptor->apiVersion;
	p_info.path = p_path;

	if (descriptor->apiVersion != kPluginApiVersion)
	{
		p_error =
			"Incompatible plugin API version " + std::to_string(descriptor->apiVersion) +
			" (WaspEngine " + m_engineVersion + " expects " + std::to_string(kPluginApiVersion) + ")";
		return EDescriptorResult::INVALID;
	}

	if (!descriptor->create || !descriptor->destroy)
	{
		p_error = "The plugin descriptor has no factory (create/destroy)";
		return EDescriptorResult::INVALID;
	}

	return EDescriptorResult::PLUGIN;
}

bool WpCore::Plugins::PluginManager::OpenLibrary(PluginRecord& p_record)
{
	p_record.library = std::make_unique<WpTools::Utils::DynamicLibrary>();

	if (!p_record.library->Open(p_record.entry.info.path))
	{
		p_record.entry.error = p_record.library->GetLastError();
		p_record.library.reset();
		return false;
	}

	auto getDescriptor = p_record.library->GetFunction<PluginGetDescriptorFunction>(kPluginEntryPoint);

	if (!getDescriptor)
	{
		p_record.entry.error = std::string{ "Missing " } + kPluginEntryPoint + " entry point";
		p_record.library.reset();
		return false;
	}

	const PluginDescriptor* descriptor = getDescriptor();

	if (!descriptor || descriptor->apiVersion != kPluginApiVersion || !descriptor->create || !descriptor->destroy)
	{
		p_record.entry.error = "Invalid plugin descriptor (Check the plugin API version)";
		p_record.library.reset();
		return false;
	}

	p_record.descriptor = *descriptor;

	return true;
}

void WpCore::Plugins::PluginManager::ReleasePlugin(PluginRecord& p_record)
{
	if (p_record.instance)
	{
		try
		{
			if (p_record.descriptor.destroy)
			{
				p_record.descriptor.destroy(p_record.instance);
			}
		}
		catch (...)
		{
			WPLOG_ERROR("Plugin \"" + p_record.entry.info.name + "\" threw while being destroyed");
		}

		p_record.instance = nullptr;
	}

	p_record.library.reset();
	p_record.descriptor = PluginDescriptor{};
}

WpCore::Plugins::PluginManager::PluginRecord* WpCore::Plugins::PluginManager::FindRecord(const std::string& p_name)
{
	const auto found = std::find_if(m_plugins.begin(), m_plugins.end(), [&p_name](const PluginRecord& p_record)
	{
		return p_record.entry.info.name == p_name;
	});

	return found != m_plugins.end() ? &*found : nullptr;
}

const WpCore::Plugins::PluginManager::PluginRecord* WpCore::Plugins::PluginManager::FindRecord(const std::string& p_name) const
{
	const auto found = std::find_if(m_plugins.begin(), m_plugins.end(), [&p_name](const PluginRecord& p_record)
	{
		return p_record.entry.info.name == p_name;
	});

	return found != m_plugins.end() ? &*found : nullptr;
}

bool WpCore::Plugins::PluginManager::IsLibraryFile(const std::filesystem::path& p_path)
{
	const std::string extension = p_path.extension().string();

	if (extension.empty())
	{
		return false;
	}

	if (extension == WpTools::Utils::DynamicLibrary::GetFileExtension())
	{
		return true;
	}

	/* Versioned libraries (libFoo.so.2) are plugins too */
	const std::string prefix = std::string{ WpTools::Utils::DynamicLibrary::GetFileExtension() } + ".";

	return extension.rfind(prefix, 0) == 0;
}
