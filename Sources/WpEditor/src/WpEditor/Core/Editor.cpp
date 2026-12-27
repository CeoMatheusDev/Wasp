/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpEditor/Core/EditorActions.h"
#include <tracy/Tracy.hpp>

#include <filesystem>

#include <WpDebug/Logger.h>

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Helpers/GUIDrawer.h>
#include <WpCore/Helpers/GUIHelpers.h>
#include <WpCore/Plugins/PluginManager.h>

#include <WpCore/ResourceManagement/MaterialManager.h>
#include <WpCore/ResourceManagement/ModelManager.h>
#include <WpCore/ResourceManagement/TextureManager.h>

#include <WpRendering/Resources/Parsers/EmbeddedAssetPath.h>

#include <WpTools/Utils/PathParser.h>
#include <WpTools/Utils/SystemCalls.h>

#include <WpEditor/Core/Editor.h>
#include <WpEditor/Core/EditorEvents.h>
#include <WpEditor/Core/Tools/BuildTool.h>
#include <WpEditor/Panels/AssetBrowser.h>
#include <WpEditor/Panels/BuildReportPanel.h>
#include <WpEditor/Panels/ItemPicker.h>
#include <WpEditor/Panels/AssetProperties.h>
#include <WpEditor/Panels/AssetView.h>
#include <WpEditor/Panels/Console.h>
#include <WpEditor/Panels/FrameInfo.h>
#include <WpEditor/Panels/GameView.h>
#include <WpEditor/Panels/HardwareInfo.h>
#include <WpEditor/Panels/Hierarchy.h>
#include <WpEditor/Panels/Inspector.h>
#include <WpEditor/Panels/MaterialEditor.h>
#include <WpEditor/Panels/MenuBar.h>
#include <WpEditor/Panels/PluginsPanel.h>
#include <WpEditor/Panels/ProjectSettings.h>
#include <WpEditor/Panels/SceneView.h>
#include <WpEditor/Panels/TextureDebugger.h>
#include <WpEditor/Panels/Toolbar.h>
#include <WpEditor/Settings/EditorSettings.h>
#include <WpEditor/Utils/FileSystem.h>
#include <WpPhysics/Core/PhysicsEngine.h>
#include <WpUI/Settings/PanelWindowSettings.h>

using namespace WpCore::ResourceManagement;
using namespace WpEditor::Panels;
using namespace WpRendering::Resources::Loaders;
using namespace WpRendering::Resources::Parsers;

WpEditor::Core::Editor::Editor(Context& p_context) :
	m_context(p_context),
	m_panelsManager(m_canvas),
	m_editorActions(m_context, m_panelsManager),
	m_layoutManager(*p_context.uiManager)
{
	SetupUI();

	/* Restore (or create) the layout of this project */
	m_layoutManager.Initialize(
		Utils::FileSystem::kLayoutsFolderPath,
		m_context.projectFile.stem().string(),
		std::filesystem::current_path() / "Config" / "layout.ini"
	);

	SetupTools();
	SetupPlugins();

	m_context.sceneManager.LoadDefaultScene();
}

WpEditor::Core::Editor::~Editor()
{
	/* Plugins must be unloaded before the editor services they use go away */
	if (m_pluginManager)
	{
		m_pluginManager->UnloadAll();

		WpCore::Global::ServiceLocator::Revoke<WpCore::Plugins::PluginManager>();
		WpCore::Global::ServiceLocator::Revoke<EditorToolRegistry>();
		WpCore::Global::ServiceLocator::Revoke<EditorToolHost>();
	}

	m_toolRegistry.DetachAll();
	m_layoutManager.Shutdown();
	Settings::EditorSettings::Save();
	m_context.sceneManager.UnloadCurrentScene();
}

void WpEditor::Core::Editor::SetupTools()
{
	m_toolHost = std::make_unique<EditorToolHost>(EditorToolHost{
		m_context,
		m_editorActions,
		m_panelsManager,
		m_eventBus,
		m_commandStack,
		m_layoutManager,
		m_toolRegistry
	});

	m_editorActions.SetToolHost(m_toolHost.get());

	m_toolRegistry.Register<Tools::BuildTool>(m_toolHost.get());

	m_eventBus.Subscribe<BuildFinishedEvent>([this](const BuildFinishedEvent& p_event)
	{
		if (!m_buildReportPanel)
		{
			return;
		}

		m_buildReportPanel->SetReport(p_event.report);

		if (p_event.succeeded)
		{
			m_buildReportPanel->Open();
		}
	});
}

void WpEditor::Core::Editor::SetupPlugins()
{
	m_pluginManager = std::make_unique<WpCore::Plugins::PluginManager>(Utils::FileSystem::GetPluginsFolderPath());

	/* Editor services offered to the plugins (See WpCore/Plugins/PluginContext.h) */
	WpCore::Global::ServiceLocator::Provide<WpCore::Plugins::PluginManager>(*m_pluginManager);
	WpCore::Global::ServiceLocator::Provide<EditorToolHost>(*m_toolHost);
	WpCore::Global::ServiceLocator::Provide<EditorToolRegistry>(m_toolRegistry);

	std::error_code folderError;
	std::filesystem::create_directories(m_pluginManager->GetPluginDirectory(), folderError);

	if (folderError)
	{
		WPLOG_WARNING(
			"Cannot create the plugin folder \"" + m_pluginManager->GetPluginDirectory().string() + "\": " + folderError.message()
		);
	}

	if (!Settings::EditorSettings::PluginsEnabled.Get())
	{
		WPLOG_INFO("Plugins are disabled in the editor settings (Plugins > Plugin Manager)");
		return;
	}

	m_pluginManager->Discover();

	for (const auto& name : Settings::EditorSettings::GetEnabledPluginNames())
	{
		m_pluginManager->Load(name);
	}
}

void WpEditor::Core::Editor::SetupUI()
{
	WpUI::Settings::PanelWindowSettings settings;
	settings.closable = true;
	settings.collapsable = true;
	settings.dockable = true;

	WpCore::Helpers::GUIHelpers::SetPickerProvider(
		[this](WpCore::Helpers::GUIHelpers::PickerItemList p_items, std::string p_title) {
			m_itemPicker->Open(std::move(p_items), std::move(p_title));
		}
	);

	WpCore::Helpers::GUIHelpers::SetPickerSearchTextProvider(
		[this]() { return m_itemPicker->GetSearchText(); }
	);

	WpCore::Helpers::GUIHelpers::SetIconProvider(
		[this](WpTools::Utils::PathParser::EFileType p_fileType) -> uint32_t {
			auto* texture = m_context.editorResources->GetTexture(WpTools::Utils::PathParser::FileTypeToString(p_fileType));
			return texture ? texture->GetTexture().GetID() : 0;
		}
	);

	WpCore::Helpers::GUIHelpers::SetOpenProvider(
		[this](const std::string& p_path)
		{
			using EFileType = WpTools::Utils::PathParser::EFileType;
			const auto fileType = WpTools::Utils::PathParser::GetFileType(p_path);
			const auto path = WpTools::Utils::PathParser::MakeNonWindowsStyle(p_path);
			const auto embeddedAssetPath = ParseEmbeddedAssetPath(path);
			const bool isEmbeddedTexture = embeddedAssetPath && ParseEmbeddedTextureIndex(embeddedAssetPath->assetName).has_value();

			auto openInAssetView = [&](auto* p_resource)
			{
				if (!p_resource) return;
				auto& assetView = EDITOR_PANEL(AssetView, "Asset View");
				assetView.SetResource(AssetView::ViewableResource{ p_resource });
				assetView.Open();
				assetView.Focus();
			};

			if (fileType == EFileType::TEXTURE || isEmbeddedTexture)
			{
				openInAssetView(WPSERVICE(TextureManager).GetResource(path));
			}
			else if (fileType == EFileType::MODEL)
			{
				openInAssetView(WPSERVICE(ModelManager).GetResource(path));
			}
			else if (fileType == EFileType::MATERIAL)
			{
				auto* material = WPSERVICE(MaterialManager).GetResource(path);
				openInAssetView(material);
				if (material)
				{
					auto& materialEditor = EDITOR_PANEL(MaterialEditor, "Material Editor");
					EDITOR_EXEC(DelayAction([material, &materialEditor]() {
						materialEditor.SetTarget(*material);
						materialEditor.Open();
						materialEditor.Focus();
					}));
				}
			}
			else if (fileType == EFileType::SCENE)
			{
				EDITOR_EXEC(LoadSceneFromDisk(path));
			}
			else if (fileType == EFileType::SCRIPT || fileType == EFileType::SHADER || fileType == EFileType::SHADER_PART)
			{
				EDITOR_EXEC(OpenInCodeEditor(m_editorActions.GetRealPath(path)));
			}
			else
			{
				// SOUND, FONT, UNKNOWN → open with OS default
				WpTools::Utils::SystemCalls::OpenFile(EDITOR_EXEC(GetRealPath(path)));
			}
		}
	);

	// Provide the actor icon ID for ActorField widgets.
	if (auto* actorTexture = m_context.editorResources->GetTexture("Actor"))
		WpCore::Helpers::GUIHelpers::SetActorIconID(actorTexture->GetTexture().GetID());

	// Provide asset existence checker so AssetFields show "(Missing Reference)" for invalid paths.
	WpCore::Helpers::GUIHelpers::SetAssetExistsChecker(
		[this](const std::string& p_path)
		{
			const std::string path = WpTools::Utils::PathParser::MakeNonWindowsStyle(p_path);

			if (const auto embeddedAssetPath = ParseEmbeddedAssetPath(path); embeddedAssetPath)
			{
				const bool isEmbeddedMaterial = ParseEmbeddedMaterialIndex(embeddedAssetPath->assetName).has_value();
				const bool isEmbeddedTexture = ParseEmbeddedTextureIndex(embeddedAssetPath->assetName).has_value();

				if (isEmbeddedMaterial || isEmbeddedTexture)
				{
					return std::filesystem::exists(m_editorActions.GetRealPath(embeddedAssetPath->modelPath));
				}

				return false;
			}

			return std::filesystem::exists(m_editorActions.GetRealPath(path));
		}
	);

	// Provide actor selection so double-clicking an ActorField selects it in the inspector.
	WpCore::Helpers::GUIHelpers::SetActorSelectionProvider(
		[this](uint64_t p_guid)
		{
			// Defer to next frame — selecting an actor rebuilds the inspector widget tree,
			// which would corrupt iteration if called directly from within DrawWidgets().
			EDITOR_EXEC(DelayAction([this, p_guid]()
			{
				auto* scene = m_context.sceneManager.GetCurrentScene();
				if (!scene) return;
				auto* actor = scene->FindActorByGUID(p_guid);
				if (actor)
					EDITOR_EXEC(SelectActor(*actor));
			}));
		}
	);

	m_panelsManager.CreatePanel<Panels::MenuBar>("Menu Bar");
	m_panelsManager.CreatePanel<Panels::AssetBrowser>("Asset Browser", true, settings);
	m_panelsManager.CreatePanel<Panels::HardwareInfo>("Hardware Info", false, settings);
	m_panelsManager.CreatePanel<Panels::FrameInfo>("Frame Info", true, settings);
	m_panelsManager.CreatePanel<Panels::Console>("Console", true, settings);
	m_panelsManager.CreatePanel<Panels::AssetView>("Asset View", false, settings);
	m_panelsManager.CreatePanel<Panels::Hierarchy>("Hierarchy", true, settings);
	m_panelsManager.CreatePanel<Panels::Inspector>("Inspector", true, settings);
	m_panelsManager.CreatePanel<Panels::SceneView>("Scene View", true, settings);
	m_panelsManager.CreatePanel<Panels::GameView>("Game View", true, settings);
	m_panelsManager.CreatePanel<Panels::Toolbar>("Toolbar", true, settings);
	m_panelsManager.CreatePanel<Panels::MaterialEditor>("Material Editor", false, settings);
	m_panelsManager.CreatePanel<Panels::ProjectSettings>("Project Settings", false, settings);
	m_panelsManager.CreatePanel<Panels::AssetProperties>("Asset Properties", false, settings);
	m_panelsManager.CreatePanel<Panels::TextureDebugger>("Texture Debugger", false, settings);
	m_panelsManager.CreatePanel<Panels::BuildReportPanel>("Build Report", false, settings);
	m_panelsManager.CreatePanel<Panels::PluginsPanel>("Plugins", false, settings);

	m_buildReportPanel = &m_panelsManager.GetPanelAs<Panels::BuildReportPanel>("Build Report");
	m_pluginsPanel = &m_panelsManager.GetPanelAs<Panels::PluginsPanel>("Plugins");

	// Needs to be called after all panels got created, because some settings in this menu depend on other panels
	m_panelsManager.GetPanelAs<Panels::MenuBar>("Menu Bar").InitializeSettingsMenu();

	m_canvas.MakeDockspace(true);
	m_context.uiManager->SetCanvas(m_canvas);

	m_itemPicker = std::make_unique<WpEditor::Panels::ItemPicker>(
		false,
		WpUI::Settings::PanelWindowSettings{ .closable = true }
	);

	m_canvas.AddPanel(*m_itemPicker);
}

WpEditor::Core::EditorEventBus& WpEditor::Core::Editor::GetEventBus()
{
	return m_eventBus;
}

WpEditor::Core::CommandStack& WpEditor::Core::Editor::GetCommandStack()
{
	return m_commandStack;
}

WpEditor::Core::EditorToolRegistry& WpEditor::Core::Editor::GetToolRegistry()
{
	return m_toolRegistry;
}

WpEditor::Core::LayoutManager& WpEditor::Core::Editor::GetLayoutManager()
{
	return m_layoutManager;
}

WpCore::Plugins::PluginManager& WpEditor::Core::Editor::GetPluginManager()
{
	return *m_pluginManager;
}

void WpEditor::Core::Editor::PreUpdate()
{
	ZoneScopedN("Editor Pre-Update");
	m_context.device->PollEvents();
}

void WpEditor::Core::Editor::Update(float p_deltaTime)
{
	// Disable mouse input when the cursor is locked during gameplay or view interaction.
	const bool mouseEnabled = m_context.window->GetCursorMode() != WpWindowing::Cursor::ECursorMode::DISABLED;
	m_context.uiManager->EnableMouse(mouseEnabled);

	HandleGlobalShortcuts();
	UpdateCurrentEditorMode(p_deltaTime);
	RenderViews(p_deltaTime);
	UpdateEditorPanels(p_deltaTime);
	m_toolRegistry.Update(p_deltaTime);

	/* Plugin actions are applied here: outside of the widget drawing phase */
	if (m_pluginsPanel)
	{
		m_pluginsPanel->RefreshIfNeeded();
	}

	if (m_pluginManager)
	{
		m_pluginManager->Update(p_deltaTime);
	}

	RenderEditorUI(p_deltaTime);
	m_editorActions.ExecuteDelayedActions();
}

void WpEditor::Core::Editor::HandleGlobalShortcuts()
{
	auto& sceneView = EDITOR_PANEL(SceneView, "Scene View");
	auto& hierarchy = EDITOR_PANEL(Hierarchy, "Hierarchy");
	const bool isSceneViewFocused = sceneView.IsFocused();
	const bool isHierarchyFocused = hierarchy.IsFocused();

	// If the [Del] key is pressed while an actor is selected and the Scene View or Hierarchy is focused
	if (m_context.inputManager->IsKeyPressed(WpWindowing::Inputs::EKey::KEY_DELETE) && EDITOR_EXEC(IsAnyActorSelected()) && (isSceneViewFocused || isHierarchyFocused))
	{
		EDITOR_EXEC(DestroyActor(EDITOR_EXEC(GetSelectedActor())));
	}

	const bool isControlPressed =
		m_context.inputManager->GetKeyState(WpWindowing::Inputs::EKey::KEY_LEFT_CONTROL) == WpWindowing::Inputs::EKeyState::KEY_DOWN ||
		m_context.inputManager->GetKeyState(WpWindowing::Inputs::EKey::KEY_RIGHT_CONTROL) == WpWindowing::Inputs::EKeyState::KEY_DOWN;

	/* Undo / redo */
	if (isControlPressed)
	{
		if (m_context.inputManager->IsKeyPressed(WpWindowing::Inputs::EKey::KEY_Z))
		{
			WPLOG_INFO(m_commandStack.Undo()
				? "Undo: " + m_commandStack.GetRedoName()
				: "Nothing to undo.");
		}
		else if (m_context.inputManager->IsKeyPressed(WpWindowing::Inputs::EKey::KEY_Y))
		{
			WPLOG_INFO(m_commandStack.Redo()
				? "Redo: " + m_commandStack.GetUndoName()
				: "Nothing to redo.");
		}
	}

	if (isControlPressed && (isSceneViewFocused || isHierarchyFocused))
	{
		if (m_context.inputManager->IsKeyPressed(WpWindowing::Inputs::EKey::KEY_C) && EDITOR_EXEC(IsAnyActorSelected()))
		{
			EDITOR_EXEC(CopyActor(EDITOR_EXEC(GetSelectedActor())));
		}

		if (m_context.inputManager->IsKeyPressed(WpWindowing::Inputs::EKey::KEY_V))
		{
			WpCore::ECS::Actor* parent = nullptr;

			if (EDITOR_EXEC(IsAnyActorSelected()))
			{
				parent = &EDITOR_EXEC(GetSelectedActor());
			}

			EDITOR_EXEC(PasteActor(parent));
		}
	}
}

void WpEditor::Core::Editor::UpdateCurrentEditorMode(float p_deltaTime)
{
	if (auto editorMode = m_editorActions.GetCurrentEditorMode(); editorMode == EditorActions::EEditorMode::PLAY || editorMode == EditorActions::EEditorMode::FRAME_BY_FRAME)
		UpdatePlayMode(p_deltaTime);
	else
		UpdateEditMode(p_deltaTime);

	{
		ZoneScopedN("Scene garbage collection");
		m_context.sceneManager.GetCurrentScene()->CollectGarbages();
		m_context.sceneManager.Update();
	}
}

void WpEditor::Core::Editor::UpdatePlayMode(float p_deltaTime)
{
	auto currentScene = m_context.sceneManager.GetCurrentScene();
	std::uint32_t simulationStepCount = 0;

	{
		ZoneScopedN("Physics Update");
		simulationStepCount = m_context.physicsEngine->Update(p_deltaTime);
	}

	if (simulationStepCount > 0)
	{
		ZoneScopedN("Fixed Update");

		/* The physics simulated as many fixed steps as the frame time required, so must the
		 * fixed update: every call is given the fixed time step instead of the frame time */
		const float fixedDeltaTime = m_context.physicsEngine->GetFixedTimeStep();

		for (auto remainingSteps = simulationStepCount; remainingSteps > 0; --remainingSteps)
			currentScene->FixedUpdate(fixedDeltaTime);
	}

	{
		ZoneScopedN("Update");
		currentScene->Update(p_deltaTime);
	}

	{
		ZoneScopedN("Late Update");
		currentScene->LateUpdate(p_deltaTime);
	}

	{
		ZoneScopedN("Audio Update");
		m_context.audioEngine->Update();
	}

	if (m_editorActions.GetCurrentEditorMode() == EditorActions::EEditorMode::FRAME_BY_FRAME)
		m_editorActions.PauseGame();

	if (m_context.inputManager->IsKeyPressed(WpWindowing::Inputs::EKey::KEY_ESCAPE))
		m_editorActions.StopPlaying();
}

void WpEditor::Core::Editor::UpdateEditMode(float p_deltaTime)
{
	if (m_context.inputManager->IsKeyPressed(WpWindowing::Inputs::EKey::KEY_F5))
		m_editorActions.StartPlaying();
}

void WpEditor::Core::Editor::UpdateEditorPanels(float p_deltaTime)
{
	auto& menuBar = m_panelsManager.GetPanelAs<WpEditor::Panels::MenuBar>("Menu Bar");
	auto& frameInfo = m_panelsManager.GetPanelAs<WpEditor::Panels::FrameInfo>("Frame Info");
	auto& hardwareInfo = m_panelsManager.GetPanelAs<WpEditor::Panels::HardwareInfo>("Hardware Info");
	auto& sceneView = m_panelsManager.GetPanelAs<WpEditor::Panels::SceneView>("Scene View");
	auto& gameView = m_panelsManager.GetPanelAs<WpEditor::Panels::GameView>("Game View");
	auto& assetView = m_panelsManager.GetPanelAs<WpEditor::Panels::AssetView>("Asset View");
	auto& textureDebugger = m_panelsManager.GetPanelAs<WpEditor::Panels::TextureDebugger>("Texture Debugger");

	menuBar.HandleShortcuts(p_deltaTime);

	if (m_elapsedFrames == 1) // Let the first frame happen and then make the scene view the first seen view
		sceneView.Focus();
	
	m_lastFocusedView =
		sceneView.IsVisible() && sceneView.IsFocused() ? sceneView :
		gameView.IsVisible() && gameView.IsFocused() ? gameView :
		assetView.IsVisible() && assetView.IsFocused() ? assetView :
		m_lastFocusedView;

	if (frameInfo.IsOpened())
	{
		ZoneScopedN("Frame Info Update");
		frameInfo.Update(m_lastFocusedView, p_deltaTime);
	}

	if (textureDebugger.IsOpened())
	{
		ZoneScopedN("Texture Debugger Update");
		textureDebugger.Update(p_deltaTime);
	}
}

void WpEditor::Core::Editor::RenderViews(float p_deltaTime)
{
	auto& assetView = m_panelsManager.GetPanelAs<WpEditor::Panels::AssetView>("Asset View");
	auto& sceneView = m_panelsManager.GetPanelAs<WpEditor::Panels::SceneView>("Scene View");
	auto& gameView = m_panelsManager.GetPanelAs<WpEditor::Panels::GameView>("Game View");

	{
		ZoneScopedN("Editor Views Update");

		if (assetView.IsOpened())
		{
			assetView.Update(p_deltaTime);
		}

		if (gameView.IsOpened())
		{
			gameView.Update(p_deltaTime);
		}

		if (sceneView.IsOpened())
		{
			sceneView.Update(p_deltaTime);
		}
	}

	if (assetView.IsOpened() && assetView.IsVisible())
	{
		ZoneScopedN("Asset View Rendering");
		assetView.Render();
	}

	if (gameView.IsOpened() && gameView.IsVisible())
	{
		ZoneScopedN("Game View Rendering");
		gameView.Render();
	}

	if (sceneView.IsOpened() && sceneView.IsVisible())
	{
		ZoneScopedN("Scene View Rendering");
		sceneView.Render();
	}
}

void WpEditor::Core::Editor::RenderEditorUI(float p_deltaTime)
{
	ZoneScopedN("Editor UI Rendering");

	EDITOR_CONTEXT(uiManager)->Render();
}

void WpEditor::Core::Editor::PostUpdate()
{
	ZoneScopedN("Editor Post-Update");

	m_context.window->SwapBuffers();
	m_context.inputManager->ClearEvents();
	m_context.driver->OnFrameCompleted();
	++m_elapsedFrames;
}
