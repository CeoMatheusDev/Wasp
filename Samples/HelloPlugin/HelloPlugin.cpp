/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

/**
* Reference plugin of WaspEngine (See Docs/Plugins.md).
*
* It registers an editor tool that logs its own lifecycle, which exercises the whole plugin path:
* discovery, factory, OnLoad, OnUpdate (through the tool registry), OnUnload and library unload.
*/

#include <memory>
#include <string>

#include <WpDebug/Logger.h>

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Plugins/IPlugin.h>
#include <WpCore/Plugins/PluginApi.h>
#include <WpCore/Plugins/PluginContext.h>

#include <WpEditor/Core/EditorToolHost.h>
#include <WpEditor/Core/EditorToolRegistry.h>
#include <WpEditor/Core/IEditorTool.h>

namespace
{
	constexpr const char* kToolName = "Hello Tool";
	constexpr int kLogIntervalSeconds = 5;

	/**
	* Editor tool registered by the plugin
	*/
	class HelloTool final : public WpEditor::Core::IEditorTool
	{
	public:
		std::string GetName() const override { return kToolName; }
		std::string GetCategory() const override { return "Plugins"; }
		int GetPriority() const override { return 500; }

		void OnAttach(WpEditor::Core::EditorToolHost& p_host) override
		{
			static_cast<void>(p_host);
			WPLOG_INFO("[HelloPlugin] Tool attached to the editor");
		}

		void OnDetach() override
		{
			WPLOG_INFO("[HelloPlugin] Tool detached from the editor");
		}

		void OnUpdate(float p_deltaTime) override
		{
			m_elapsedSeconds += p_deltaTime;

			while (m_elapsedSeconds >= static_cast<float>(kLogIntervalSeconds))
			{
				m_elapsedSeconds -= static_cast<float>(kLogIntervalSeconds);
				WPLOG_INFO("[HelloPlugin] Alive for " + std::to_string(++m_aliveSeconds) + "s");
			}
		}

	private:
		float m_elapsedSeconds = 0.0f;
		int m_aliveSeconds = 0;
	};

	/**
	* The plugin itself
	*/
	class HelloPlugin final : public WpCore::Plugins::IPlugin
	{
	public:
		~HelloPlugin() override
		{
			WPLOG_INFO("[HelloPlugin] Plugin instance destroyed");
		}

		void OnLoad(WpCore::Plugins::PluginContext& p_context) override
		{
			WPLOG_INFO(
				"[HelloPlugin] Plugin \"" + p_context.GetInfo().name + "\" loaded on WaspEngine " +
				std::string{ p_context.GetEngineVersion() }
			);

			if (!p_context.HasService<WpEditor::Core::EditorToolRegistry>())
			{
				WPLOG_WARNING("[HelloPlugin] No editor tool registry: this plugin is meant to run inside the editor");
				return;
			}

			auto& registry = p_context.GetService<WpEditor::Core::EditorToolRegistry>();
			auto& host = p_context.GetService<WpEditor::Core::EditorToolHost>();

			registry.Register(std::make_unique<HelloTool>(), &host);
		}

		void OnUnload() override
		{
			/* The tool lives in this library: it must be gone before the library is closed */
			if (auto* registry = WpCore::Global::ServiceLocator::TryGet<WpEditor::Core::EditorToolRegistry>())
			{
				registry->Unregister(kToolName);
			}

			WPLOG_INFO("[HelloPlugin] Plugin unloaded");
		}
	};

	WpCore::Plugins::IPlugin* CreatePlugin(WpCore::Plugins::PluginContext& p_context)
	{
		static_cast<void>(p_context);

		return new HelloPlugin{};
	}

	void DestroyPlugin(WpCore::Plugins::IPlugin* p_plugin)
	{
		delete p_plugin;
	}

	const WpCore::Plugins::PluginDescriptor kDescriptor{
		WpCore::Plugins::kPluginApiVersion,
		"Hello Plugin",
		"1.0.0",
		"WaspEngine",
		"Sample editor plugin: registers an editor tool that logs its lifecycle",
		&CreatePlugin,
		&DestroyPlugin
	};
}

extern "C" const WpCore::Plugins::PluginDescriptor* WaspPlugin_GetDescriptor()
{
	return &kDescriptor;
}
