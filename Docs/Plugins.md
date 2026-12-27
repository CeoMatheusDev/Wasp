# Editor and engine plugins

WaspEngine can extend itself at runtime with **plugin libraries**: independent shared libraries
(`.so`, `.dylib`, `.dll`) that the host loads, ticks and unloads without recompiling or restarting
the editor.

The feature lives in two places:

| Layer | Location | Responsibility |
| --- | --- | --- |
| Core | `Sources/WpCore/include/WpCore/Plugins` + `Sources/WpCore/src/WpCore/Plugins` | Plugin ABI (`IPlugin`, `PluginContext`, `PluginDescriptor`), discovery, load/unload, lifecycle |
| Platform | `Sources/WpTools/include/WpTools/Utils/DynamicLibrary.h` | `dlopen` / `LoadLibrary` wrapper used by the core |
| Editor | `Sources/WpEditor/{include,src}/WpEditor/Panels/PluginsPanel` | Plugin manager UI, enable/disable option, startup list |

> `WpUI/Plugins` is a different concept: those are *UI behaviour* plugins attached to widgets
> (drag and drop, contextual menus). The system described here is about engine/editor features
> shipped as separate libraries.

## Plugin folder

The editor scans the `Plugins` folder **next to its executable** — that is
`Build/<config>/Plugins` for the usual build layout. `WpTools::Utils::SystemCalls::GetExecutablePath`
is used to resolve it, so the editor can be started from any working directory.

The folder is created automatically at startup (and by `Plugins > Open plugins folder`). Every
shared library of that folder is inspected:

- a library exporting the plugin entry point and a compatible API version is listed as a plugin;
- a library exporting the entry point but with an incompatible API version (or an invalid
  descriptor) is listed as `Failed` with the reason;
- a library without the entry point is silently ignored, so the folder can hold helper libraries.

Duplicated plugin names are rejected: the first library wins and the duplicate is logged.

## Writing a plugin

A plugin is a shared library exporting one C symbol:

```cpp
extern "C" const WpCore::Plugins::PluginDescriptor* WaspPlugin_GetDescriptor();
```

The descriptor describes the plugin and provides the factory used by the host:

```cpp
#include <WpCore/Plugins/IPlugin.h>
#include <WpCore/Plugins/PluginApi.h>
#include <WpCore/Plugins/PluginContext.h>

class MyPlugin final : public WpCore::Plugins::IPlugin
{
public:
	void OnLoad(WpCore::Plugins::PluginContext& p_context) override
	{
		// p_context.GetInfo(), p_context.GetEngineVersion(), p_context.GetService<T>()...
	}

	void OnUnload() override
	{
		// Release every service this plugin registered
	}

	void OnUpdate(float p_deltaTime) override
	{
		// Called once per frame while the plugin is loaded
		static_cast<void>(p_deltaTime);
	}
};

namespace
{
	WpCore::Plugins::IPlugin* CreatePlugin(WpCore::Plugins::PluginContext& p_context)
	{
		return new MyPlugin{};
	}

	void DestroyPlugin(WpCore::Plugins::IPlugin* p_plugin)
	{
		delete p_plugin;
	}

	const WpCore::Plugins::PluginDescriptor kDescriptor{
		WpCore::Plugins::kPluginApiVersion,
		"My Plugin",
		"1.0.0",
		"Author",
		"One line describing what the plugin does",
		&CreatePlugin,
		&DestroyPlugin
	};
}

extern "C" const WpCore::Plugins::PluginDescriptor* WaspPlugin_GetDescriptor()
{
	return &kDescriptor;
}
```

### Editor plugins

An editor plugin reaches the editor through the services published in the `ServiceLocator` when
the plugin is loaded:

| Service | Type | Use |
| --- | --- | --- |
| `WpEditor::Core::EditorToolRegistry` | `EditorToolRegistry&` | Register/unregister `IEditorTool` implementations |
| `WpEditor::Core::EditorToolHost` | `EditorToolHost&` | Services handed to the tools (context, panels, event bus, commands, layouts) |
| `WpCore::Plugins::PluginManager` | `PluginManager&` | Current plugin manager |

```cpp
#include <memory>

#include <WpEditor/Core/EditorToolHost.h>
#include <WpEditor/Core/EditorToolRegistry.h>
#include <WpEditor/Core/IEditorTool.h>

class MyTool final : public WpEditor::Core::IEditorTool
{
public:
	std::string GetName() const override { return "My Tool"; }
	std::string GetCategory() const override { return "Plugins"; }
	void OnUpdate(float p_deltaTime) override { /* ... */ static_cast<void>(p_deltaTime); }
};

void MyPlugin::OnLoad(WpCore::Plugins::PluginContext& p_context)
{
	auto& registry = p_context.GetService<WpEditor::Core::EditorToolRegistry>();
	auto& host = p_context.GetService<WpEditor::Core::EditorToolHost>();

	registry.Register(std::make_unique<MyTool>(), &host);
}

void MyPlugin::OnUnload()
{
	WpCore::Global::ServiceLocator::Get<WpEditor::Core::EditorToolRegistry>().Unregister("My Tool");
}
```

The plugins are unloaded **before** the editor destroys its tools, so `OnUnload` is always called
while the registry is still alive.

### Building a plugin

On Linux the editor exports its own symbols (`-rdynamic`), so a plugin only needs the engine
headers: every engine symbol is resolved from the host executable when the library is loaded.

```bash
clang++ -std=c++20 -shared -fPIC -o Build/Debug/Plugins/libHelloPlugin.so Samples/HelloPlugin/HelloPlugin.cpp \
  -ISources/WpAudio/include -ISources/WpCore/include -ISources/WpDebug/include \
  -ISources/WpEditor/include -ISources/WpMaths/include -ISources/WpPhysics/include \
  -ISources/WpRendering/include -ISources/WpTools/include -ISources/WpUI/include \
  -ISources/WpWindowing/include \
  -Ipremake/SDL3/linux -IDependencies/SDL3-3.2.30/include \
  -IDependencies/Vulkan-Headers-1.4.372/include -IDependencies/ImGui-1.92.7/include \
  -DLUA_SCRIPTING
```

`Samples/HelloPlugin` is the reference implementation of this document; it registers an editor
tool that logs its own lifecycle.

## Plugin manager (editor)

The panel is opened from `Plugins > Plugin Manager` and lists every plugin found in the folder:

- **Rescan plugins folder** — scans the folder again (loaded plugins stay loaded).
- **Enable plugins** — master switch. When unchecked, every plugin is unloaded and the folder is
  not scanned at startup. The option is persisted in the editor settings.
- **Load / Unload / Reload** — apply immediately, without restarting the editor.
- **Load on startup** — per plugin, defines whether it is loaded automatically on the next start.
- **Open plugins folder** — opens the folder where plugin libraries must be dropped.

The state is stored in `editor.ini` (see `WpEditor::Settings::EditorSettings`):

| Key | Meaning |
| --- | --- |
| `plugins_enabled` | Master switch (`true`/`false`) |
| `enabled_plugins` | Plugin names loaded at startup, separated by `;` |

## Lifecycle and error handling

1. `Discover()` reads the descriptor of every library and validates it (name, factory, API version).
2. `Load()` opens the library, calls the plugin factory, then `IPlugin::OnLoad` with a
   `PluginContext`.
3. While loaded, `PluginManager::Update(deltaTime)` forwards the frame to `IPlugin::OnUpdate`.
4. `Unload()` calls `IPlugin::OnUnload`, then the plugin factory `destroy`, then closes the library.

Every plugin call is wrapped in a `try`/`catch`: a plugin that throws during load, update or unload
is reported in the console and disabled instead of taking the editor down.

## API versioning

`WpCore::Plugins::kPluginApiVersion` identifies the plugin ABI. Bump it whenever `IPlugin`,
`PluginContext` or `PluginDescriptor` changes, and rebuild the plugins: the manager refuses to load
a library built against another version and shows the mismatch in the panel.

## Limitations

- Plugins are C++ code loaded inside the host process. They must be built with the same compiler,
  the same standard library and the same build configuration (Debug/Release) as the engine;
  mixing them results in undefined behaviour.
- The plugin ABI relies on symbols exported by the host. The Linux editor links with `-rdynamic`
  for that reason. On Windows the executable would have to export the engine symbols (or the engine
  would have to be built as a DLL) — plugin loading is therefore only supported on Linux for now.
- `PluginContext` is only valid during `OnLoad`. Store the services, not the context.
- Tools registered by a plugin must be unregistered in `OnUnload`: the registry outlives the plugin
  library, and a tool living in a closed library would crash the editor on the next frame.
- Editor tools currently receive `OnUpdate` only. UI added by a plugin should be a panel created
  through `WpEditor::Core::PanelsManager::CreatePanel`.
