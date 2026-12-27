/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <memory>

#include <WpEditor/Core/CommandStack.h>
#include <WpEditor/Core/Context.h>
#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Core/EditorEventBus.h>
#include <WpEditor/Core/EditorToolHost.h>
#include <WpEditor/Core/EditorToolRegistry.h>
#include <WpEditor/Core/LayoutManager.h>
#include <WpEditor/Core/PanelsManager.h>
#include <WpEditor/Panels/AView.h>
#include <WpEditor/Panels/ItemPicker.h>
#include <WpRendering/Entities/Camera.h>
#include <WpUI/Modules/Canvas.h>

namespace WpCore::Plugins
{
	class PluginManager;
}

namespace WpEditor::Panels
{
	class BuildReportPanel;
	class PluginsPanel;
}

namespace WpEditor::Core
{
	/**
	* Handle the editor logic
	*/
	class Editor
	{
	public:
		/**
		* Constructor of the editor
		* @param p_context
		*/
		Editor(Context& p_context);

		/**
		* Destructor of the editor
		*/
		~Editor();

		/**
		* Handle panels creation and canvas binding
		*/
		void SetupUI();

		/**
		* Prepare the frame (Inputs update, screen clearing)
		*/
		void PreUpdate();

		/**
		* Editor main loop.
		* Render the scene, update panels...
		* @param p_deltaTime
		*/
		void Update(float p_deltaTime);

		/**
		* Handle editor global shortcuts
		*/
		void HandleGlobalShortcuts();

		/**
		* Update the current editor mode
		* @param p_deltaTime
		*/
		void UpdateCurrentEditorMode(float p_deltaTime);

		/**
		* Apply the play mode logic
		* @param p_deltaTime
		*/
		void UpdatePlayMode(float p_deltaTime);

		/**
		* Apply the edit mode logic
		* @param p_deltaTime
		*/
		void UpdateEditMode(float p_deltaTime);

		/**
		* Update editor panels
		* @param p_deltaTime
		*/
		void UpdateEditorPanels(float p_deltaTime);

		/**
		* Render every views (Scene View, Game View, Asset View)
		* @param p_deltaTime
		*/
		void RenderViews(float p_deltaTime);

		/**
		* Render the editor UI using ImGui
		* @param p_deltaTime
		*/
		void RenderEditorUI(float p_deltaTime);
		
		/**
		* Actually render the scene (Buffer swapping)
		* and clear input events
		*/
		void PostUpdate();

		/**
		* Returns the editor event bus (Used by tools and panels to talk to each other)
		*/
		EditorEventBus& GetEventBus();

		/**
		* Returns the undo/redo command stack
		*/
		CommandStack& GetCommandStack();

		/**
		* Returns the registry holding every editor tool
		*/
		EditorToolRegistry& GetToolRegistry();

		/**
		* Returns the layout manager
		*/
		LayoutManager& GetLayoutManager();

		/**
		* Returns the manager holding every plugin of the plugin folder
		*/
		WpCore::Plugins::PluginManager& GetPluginManager();

	private:
		/**
		* Registers the tools and connects them to the editor services
		*/
		void SetupTools();

		/**
		* Creates the plugin manager, publishes the editor services to the plugins and loads the
		* plugins enabled in the settings
		*/
		void SetupPlugins();

	private:
		uint64_t m_elapsedFrames = 0;
		WpUI::Modules::Canvas m_canvas;
		WpEditor::Core::Context& m_context;
		WpEditor::Core::PanelsManager m_panelsManager;
		WpEditor::Core::EditorActions m_editorActions;
		EditorEventBus m_eventBus;
		CommandStack m_commandStack;
		EditorToolRegistry m_toolRegistry;
		LayoutManager m_layoutManager;
		std::unique_ptr<EditorToolHost> m_toolHost;
		std::unique_ptr<WpCore::Plugins::PluginManager> m_pluginManager;
		Panels::PluginsPanel* m_pluginsPanel = nullptr;
		Panels::BuildReportPanel* m_buildReportPanel = nullptr;
		WpTools::Utils::OptRef<Panels::AView> m_lastFocusedView;
		std::unique_ptr<WpEditor::Panels::ItemPicker> m_itemPicker;
	};
}