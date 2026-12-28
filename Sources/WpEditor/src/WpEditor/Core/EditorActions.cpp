/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <charconv>
#include "WpDebug/Assertion.h"
#include "WpTools/Utils/OptRef.h"
#include <filesystem>
#include <fstream>
#include <format>
#include <iostream>
#include <map>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <tinyxml2.h>

#include <WpDebug/Logger.h>

#include <WpCore/ECS/Components/CAudioSource.h>
#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/ECS/Components/CPhysicalBox.h>
#include <WpCore/ECS/Components/CPhysicalCapsule.h>
#include <WpCore/ECS/Components/CPhysicalSphere.h>
#include <WpCore/Resources/Loaders/MaterialLoader.h>

#include <WpCore/Helpers/GUIDrawer.h>
#include <WpCore/Helpers/GUIHelpers.h>

#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Core/EditorEventBus.h>
#include <WpEditor/Core/EditorEvents.h>
#include <WpEditor/Core/EditorToolHost.h>
#include <WpEditor/Core/EditorToolRegistry.h>
#include <WpEditor/Core/LayoutManager.h>
#include <WpEditor/Core/Tools/BuildTool.h>
#include <WpEditor/Core/GizmoBehaviour.h>
#include <WpEditor/Helpers/PickerHelpers.h>
#include <WpEditor/Panels/AssetBrowser.h>
#include <WpEditor/Panels/AssetView.h>
#include <WpEditor/Panels/GameView.h>
#include <WpEditor/Panels/Inspector.h>
#include <WpEditor/Panels/MaterialEditor.h>
#include <WpEditor/Panels/ProjectSettings.h>
#include <WpEditor/Panels/SceneView.h>
#include <WpEditor/Settings/EditorSettings.h>
#include <WpEditor/Utils/FileSystem.h>
#include <WpCore/SceneSystem/PrefabOperations.h>

#include <WpTools/Utils/PathParser.h>
#include <WpTools/Utils/String.h>
#include <WpTools/Utils/SystemCalls.h>
#include <WpRendering/Data/Image.h>
#include <WpRendering/Resources/Parsers/EmbeddedAssetPath.h>

#include <WpWindowing/Dialogs/OpenFileDialog.h>
#include <WpWindowing/Dialogs/MessageBox.h>
#include <WpWindowing/Dialogs/SaveFileDialog.h>

namespace
{
	constexpr std::string_view kDefaultMaterialPath = ":Materials\\Default.wpmat";

	WpCore::ECS::Actor* ResolvePrefabInstanceRoot(WpCore::ECS::Actor& p_actor)
	{
		auto* resolvedRoot = &p_actor;

		while (resolvedRoot && !resolvedRoot->HasPrefabSource())
		{
			resolvedRoot = resolvedRoot->GetParent();
		}

		if (!resolvedRoot)
		{
			WPLOG_ERROR("Failed to resolve prefab instance root for actor \"" + p_actor.GetName() + "\": no prefab source found in actor hierarchy.");
			return nullptr;
		}

		return resolvedRoot;
	}

	bool TryParseUInt64(const char* p_text, uint64_t& p_value)
	{
		if (!p_text)
		{
			return false;
		}

		const std::string_view text{ p_text };
		const auto [parseEnd, error] = std::from_chars(text.data(), text.data() + text.size(), p_value);
		return error == std::errc{} && parseEnd == text.data() + text.size();
	}

	void RemapActorReferenceGuidsInActorNode(
		tinyxml2::XMLElement& p_actorNode,
		const std::unordered_map<uint64_t, uint64_t>& p_guidRemap)
	{
		auto* behavioursNode = p_actorNode.FirstChildElement("behaviours");

		if (!behavioursNode)
		{
			return;
		}

		for (auto* behaviourNode = behavioursNode->FirstChildElement("behaviour");
			behaviourNode;
			behaviourNode = behaviourNode->NextSiblingElement("behaviour"))
		{
			auto* dataNode = behaviourNode->FirstChildElement("data");
			auto* scriptPropertiesNode = dataNode ? dataNode->FirstChildElement("script_properties") : nullptr;

			if (!scriptPropertiesNode)
			{
				continue;
			}

			for (auto* propertyNode = scriptPropertiesNode->FirstChildElement();
				propertyNode;
				propertyNode = propertyNode->NextSiblingElement())
			{
				const char* typeAttribute = propertyNode->Attribute("type");

				if (!typeAttribute || std::string_view{ typeAttribute } != "actor")
				{
					continue;
				}

				uint64_t sourceGuid = 0;

				if (!TryParseUInt64(propertyNode->GetText(), sourceGuid))
				{
					continue;
				}

				if (const auto it = p_guidRemap.find(sourceGuid); it != p_guidRemap.end())
				{
					propertyNode->SetText(std::to_string(it->second).c_str());
				}
			}
		}
	}

	struct ActorHierarchyEntry
	{
		WpCore::ECS::Actor* actor = nullptr;
		WpCore::ECS::Actor* parent = nullptr;
	};

	void CollectActorHierarchy(
		WpCore::ECS::Actor& p_actor,
		WpCore::ECS::Actor* p_parent,
		std::vector<ActorHierarchyEntry>& p_outEntries)
	{
		p_outEntries.push_back({ &p_actor, p_parent });

		for (auto* child : p_actor.GetChildren())
		{
			CollectActorHierarchy(*child, &p_actor, p_outEntries);
		}
	}

	uint64_t GetPrefabNodeGUIDOrFallback(WpCore::ECS::Actor& p_actor)
	{
		if (p_actor.HasPrefabNodeGUID())
		{
			return p_actor.GetPrefabNodeGUID();
		}

		const uint64_t fallbackGUID = p_actor.GetGUID();
		p_actor.SetPrefabNodeGUID(fallbackGUID);
		return fallbackGUID;
	}

	WpCore::ECS::Actor* FindUnusedActorWithPrefabNodeGUID(
		const uint64_t p_prefabNodeGUID,
		const std::unordered_map<uint64_t, std::vector<WpCore::ECS::Actor*>>& p_actorsByPrefabNodeGUID,
		const std::unordered_set<WpCore::ECS::Actor*>& p_usedActors)
	{
		if (const auto found = p_actorsByPrefabNodeGUID.find(p_prefabNodeGUID); found != p_actorsByPrefabNodeGUID.end())
		{
			for (auto* actor : found->second)
			{
				if (!p_usedActors.contains(actor))
				{
					return actor;
				}
			}
		}

		return nullptr;
	}

	std::unordered_map<uint64_t, uint64_t> GatherSerializedGuidsByPrefabNodeGUID(const std::filesystem::path& p_prefabPath)
	{
		std::unordered_map<uint64_t, uint64_t> serializedGuidsByPrefabNodeGUID;

		tinyxml2::XMLDocument doc;
		if (doc.LoadFile(p_prefabPath.string().c_str()) != tinyxml2::XML_SUCCESS)
		{
			return serializedGuidsByPrefabNodeGUID;
		}

		auto* rootNode = doc.FirstChildElement("root");
		auto* prefabNode = rootNode ? rootNode->FirstChildElement("prefab") : nullptr;
		auto* actorsNode = prefabNode ? prefabNode->FirstChildElement("actors") : nullptr;
		if (!actorsNode)
		{
			return serializedGuidsByPrefabNodeGUID;
		}

		for (auto* actorNode = actorsNode->FirstChildElement("actor");
			actorNode;
			actorNode = actorNode->NextSiblingElement("actor"))
		{
			const char* serializedGuidText = actorNode->FirstChildElement("guid")
				? actorNode->FirstChildElement("guid")->GetText()
				: nullptr;
			uint64_t serializedGUID = 0;
			if (!TryParseUInt64(serializedGuidText, serializedGUID))
			{
				continue;
			}

			const char* prefabNodeGuidText = actorNode->FirstChildElement("prefab_node_guid")
				? actorNode->FirstChildElement("prefab_node_guid")->GetText()
				: nullptr;
			uint64_t prefabNodeGUID = 0;
			if (!TryParseUInt64(prefabNodeGuidText, prefabNodeGUID))
			{
				prefabNodeGUID = serializedGUID;
			}

			serializedGuidsByPrefabNodeGUID[prefabNodeGUID] = serializedGUID;
		}

		return serializedGuidsByPrefabNodeGUID;
	}

	void SetActorNodeValue(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLElement& p_actorNode, const char* p_fieldName, const std::string& p_value)
	{
		auto* field = p_actorNode.FirstChildElement(p_fieldName);

		if (!field)
		{
			field = p_doc.NewElement(p_fieldName);
			p_actorNode.InsertEndChild(field);
		}

		field->SetText(p_value.c_str());
	}

	void RemoveActorComponentsAndBehaviours(WpCore::ECS::Actor& p_actor)
	{
		const auto components = p_actor.GetComponents();

		for (const auto& component : components)
		{
			if (!dynamic_cast<WpCore::ECS::Components::CTransform*>(component.get()))
			{
				p_actor.RemoveComponent(*component);
			}
		}

		const auto behaviourNames = p_actor.GetBehavioursOrder();

		for (const auto& behaviourName : behaviourNames)
		{
			p_actor.RemoveBehaviour(behaviourName);
		}
	}

	void OverwriteActorFromPrefabTemplate(
		WpCore::ECS::Actor& p_targetActor,
		WpCore::ECS::Actor& p_templateActor,
		const std::unordered_map<uint64_t, uint64_t>& p_guidRemap,
		bool p_preserveName,
		bool p_preserveLocalTransform)
	{
		tinyxml2::XMLDocument doc;
		auto* actorsNode = doc.NewElement("actors");
		doc.InsertFirstChild(actorsNode);
		p_templateActor.OnSerialize(doc, actorsNode);

		auto* actorNode = actorsNode->FirstChildElement("actor");
		if (!actorNode)
		{
			return;
		}

		RemapActorReferenceGuidsInActorNode(*actorNode, p_guidRemap);

		SetActorNodeValue(doc, *actorNode, "id", std::to_string(p_targetActor.GetID()));
		SetActorNodeValue(doc, *actorNode, "guid", std::to_string(p_targetActor.GetGUID()));
		SetActorNodeValue(doc, *actorNode, "parent", std::to_string(p_targetActor.GetParentID()));

		const std::string previousName = p_targetActor.GetName();
		const auto previousLocalPosition = p_targetActor.transform.GetLocalPosition();
		const auto previousLocalRotation = p_targetActor.transform.GetLocalRotation();
		const auto previousLocalScale = p_targetActor.transform.GetLocalScale();

		RemoveActorComponentsAndBehaviours(p_targetActor);
		p_targetActor.OnDeserialize(doc, actorNode);

		if (p_preserveName)
		{
			p_targetActor.SetName(previousName);
		}

		if (p_preserveLocalTransform)
		{
			p_targetActor.transform.SetLocalPosition(previousLocalPosition);
			p_targetActor.transform.SetLocalRotation(previousLocalRotation);
			p_targetActor.transform.SetLocalScale(previousLocalScale);
		}
	}

	void RefreshMaterialsUsingShader(
		WpCore::ResourceManagement::MaterialManager& p_materialManager,
		WpRendering::Resources::Shader& p_shader
	)
	{
		for (const auto material : p_materialManager.GetResources() | std::views::values)
		{
			if (material && material->GetShader() == &p_shader)
			{
				material->UpdateProperties();
			}
		}
	}

	void RefreshMaterialEditorIfTargetUsesShader(WpRendering::Resources::Shader& p_shader)
	{
		auto& materialEditor = EDITOR_PANEL(WpEditor::Panels::MaterialEditor, "Material Editor");

		if (auto* targetMaterial = materialEditor.GetTarget(); targetMaterial && targetMaterial->GetShader() == &p_shader)
		{
			materialEditor.Refresh();
		}
	}

	template<typename TResourceManager, typename TAssetNameValidator>
	void MoveEmbeddedResourcesForRenamedModel(
		TResourceManager& p_resourceManager,
		const std::string& p_previousModelPath,
		const std::string& p_newModelPath,
		TAssetNameValidator p_validateAssetName
	)
	{
		std::vector<std::pair<std::string, std::string>> moves;

		for (const auto& [resourcePath, resource] : p_resourceManager.GetResources())
		{
			(void)resource;

			const auto embeddedPath = WpRendering::Resources::Parsers::ParseEmbeddedAssetPath(resourcePath.string());
			if (!embeddedPath || embeddedPath->modelPath != p_previousModelPath)
			{
				continue;
			}

			if (!p_validateAssetName(embeddedPath->assetName))
			{
				continue;
			}

			moves.emplace_back(resourcePath.string(), p_newModelPath + ":" + embeddedPath->assetName);
		}

		for (const auto& [oldPath, newPath] : moves)
		{
			if (!p_resourceManager.MoveResource(oldPath, newPath))
			{
				continue;
			}

			if (auto* resource = p_resourceManager.GetResource(newPath, false))
			{
				const_cast<std::string&>(resource->path) = newPath;
			}
		}
	}

	void MoveAllEmbeddedResourcesForRenamedModel(const std::string& p_previousModelPath, const std::string& p_newModelPath)
	{
		MoveEmbeddedResourcesForRenamedModel(
			WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::MaterialManager>(),
			p_previousModelPath,
			p_newModelPath,
			[](const std::string& p_assetName)
			{
				return WpRendering::Resources::Parsers::ParseEmbeddedMaterialIndex(p_assetName).has_value();
			}
		);

		MoveEmbeddedResourcesForRenamedModel(
			WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::TextureManager>(),
			p_previousModelPath,
			p_newModelPath,
			[](const std::string& p_assetName)
			{
				return WpRendering::Resources::Parsers::ParseEmbeddedTextureIndex(p_assetName).has_value();
			}
		);
	}

}

std::string WpEditor::Core::GetBuildTypeName(WpEditor::Core::EBuildType p_buildType)
{
	switch (p_buildType)
	{
		case WpEditor::Core::EBuildType::Debug: return "Debug";
		case WpEditor::Core::EBuildType::Release: return "Release";
		case WpEditor::Core::EBuildType::Publish: return "Publish";
	}

	WPASSERT(false, "Unknown build type used.");
	return "";
}

WpEditor::Core::EditorActions::EditorActions(Context& p_context, PanelsManager& p_panelsManager) :
	m_context(p_context), 
	m_panelsManager(p_panelsManager)
{
	WpCore::Global::ServiceLocator::Provide<WpEditor::Core::EditorActions>(*this);

	WpCore::Helpers::GUIHelpers::SetFileItemBuilder(
		[](WpTools::Utils::PathParser::EFileType p_type, std::function<void(std::string)> p_callback, bool p_searchProject, bool p_searchEngine) {
			WpCore::Helpers::GUIHelpers::PickerItemList items;
			WpEditor::Helpers::PickerHelpers::AddFileItems(items, p_type, std::move(p_callback), p_searchProject, p_searchEngine);
			return items;
		}
	);

	m_context.sceneManager.CurrentSceneSourcePathChangedEvent += [this](const std::string& p_newPath)
	{
		std::string titleExtra = " - " + (p_newPath.empty() ? "Untitled Scene" : GetResourcePath(p_newPath));
		m_context.window->SetTitle(m_context.windowSettings.title + titleExtra);
	};
}

WpEditor::Core::EditorActions::~EditorActions()
{
}

void WpEditor::Core::EditorActions::LoadEmptyScene()
{
	if (GetCurrentEditorMode() != EEditorMode::EDIT)
		StopPlaying();

	m_context.sceneManager.LoadDefaultScene();

	WPLOG_INFO("New scene created");
}

void WpEditor::Core::EditorActions::SaveSceneToDisk(WpCore::SceneSystem::Scene& p_scene, const std::string& p_path)
{
	tinyxml2::XMLDocument doc;
	tinyxml2::XMLNode* node = doc.NewElement("root");
	doc.InsertFirstChild(node);
	m_context.sceneManager.StoreCurrentSceneSourcePath(p_path);
	p_scene.OnSerialize(doc, node);
	doc.SaveFile(p_path.c_str());
}

void WpEditor::Core::EditorActions::LoadSceneFromDisk(const std::string& p_path, bool p_absolute)
{
	if (GetCurrentEditorMode() != EEditorMode::EDIT)
	{
		StopPlaying();
	}

	if (!m_context.sceneManager.LoadScene(p_path, p_absolute))
	{
		WPLOG_ERROR("Failed to load scene from disk: " + p_path);
		return;
	}

	WPLOG_INFO("Scene loaded from disk: " + m_context.sceneManager.GetCurrentSceneSourcePath());
	m_panelsManager.GetPanelAs<WpEditor::Panels::SceneView>("Scene View").Focus();

	if (m_toolHost)
	{
		m_toolHost->events.Publish(SceneEvent{ m_context.sceneManager.GetCurrentSceneSourcePath() });
	}
}

bool WpEditor::Core::EditorActions::IsCurrentSceneLoadedFromDisk() const
{
	return m_context.sceneManager.IsCurrentSceneLoadedFromDisk();
}

void WpEditor::Core::EditorActions::SaveSceneChanges()
{
	if (m_editorMode != EEditorMode::EDIT)
	{
		return;
	}

	if (IsCurrentSceneLoadedFromDisk())
	{
		auto currentScene = m_context.sceneManager.GetCurrentScene();
		WPASSERT(currentScene, "Current scene is null");

		const std::string currentScenePath = m_context.sceneManager.GetCurrentSceneSourcePath();
		SaveSceneToDisk(*currentScene, currentScenePath);
		WPLOG_INFO("Current scene saved to: " + currentScenePath);

		if (m_toolHost)
		{
			m_toolHost->events.Publish(SceneEvent{ currentScenePath });
		}
	}
	else
	{
		SaveAs();
	}
}

void WpEditor::Core::EditorActions::SaveAs()
{
	if (m_editorMode != EEditorMode::EDIT)
	{
		return;
	}

	WpWindowing::Dialogs::SaveFileDialog dialog("New Scene");
	const auto initialPath = m_context.projectAssetsPath / "New Scene";
	dialog.SetInitialDirectory(initialPath.string());
	dialog.DefineExtension("WaspEngine Scene", ".wpscene");
	dialog.Show();

	if (dialog.HasSucceeded())
	{
		if (dialog.IsFileExisting())
		{
			WpWindowing::Dialogs::MessageBox message("File already exists!", "The file \"" + dialog.GetSelectedFileName() + "\" already exists.\n\nUsing this file as the new home for your scene will erase any content stored in this file.\n\nAre you ok with that?", WpWindowing::Dialogs::MessageBox::EMessageType::WARNING, WpWindowing::Dialogs::MessageBox::EButtonLayout::YES_NO, true);
			switch (message.GetUserAction())
			{
			case WpWindowing::Dialogs::MessageBox::EUserAction::YES: break;
			default: return;
			}
		}
		
		auto currentScene = m_context.sceneManager.GetCurrentScene();
		SaveSceneToDisk(*currentScene, dialog.GetSelectedFilePath());
		WPLOG_INFO("Current scene saved to: " + dialog.GetSelectedFilePath());
	}
}

void WpEditor::Core::EditorActions::RefreshScripts()
{
	m_context.scriptEngine->Reload();
	m_panelsManager.GetPanelAs<Panels::Inspector>("Inspector").Refresh();
	if (m_context.scriptEngine->IsOk())
		WPLOG_INFO("Scripts interpretation succeeded!");
}

std::optional<std::string> WpEditor::Core::EditorActions::SelectBuildFolder()
{
	WpWindowing::Dialogs::SaveFileDialog dialog("Build location");
	dialog.DefineExtension("Game Build", "..");
	dialog.Show();
	if (dialog.HasSucceeded())
	{
		std::string selectedPath = dialog.GetSelectedFilePath();

		if (selectedPath.ends_with(".."))
		{
			selectedPath.erase(selectedPath.size() - 2);
		}

		if (!std::filesystem::exists(selectedPath))
		{
			return selectedPath;
		}
		else
		{
			WpWindowing::Dialogs::MessageBox message(
				"Folder already exists!",
				std::format("The folder \"{}\" already exists.\n\nPlease select another location and try again", selectedPath),
				WpWindowing::Dialogs::MessageBox::EMessageType::WARNING,
				WpWindowing::Dialogs::MessageBox::EButtonLayout::OK,
				true
			);

			return {};
		}
	}
	else
	{
		return {};
	}
}

void WpEditor::Core::EditorActions::Build(bool p_autoRun, bool p_tempFolder)
{
	std::filesystem::path destinationFolder;

	if (p_tempFolder)
	{
		destinationFolder = Utils::FileSystem::kEditorDataPath / "TempBuild";

		try
		{
			std::filesystem::remove_all(destinationFolder);
		}
		catch (std::filesystem::filesystem_error error)
		{
			WpWindowing::Dialogs::MessageBox message(
				"Temporary build failed",
				"The temporary folder is currently being used by another process",
				WpWindowing::Dialogs::MessageBox::EMessageType::ERROR,
				WpWindowing::Dialogs::MessageBox::EButtonLayout::OK,
				true
			);

			return;
		}
	}
	else if (auto res = SelectBuildFolder(); res.has_value())
	{
		destinationFolder = res.value();
	}
	else
	{
		return; // Operation cancelled (No folder selected)
	}

	BuildAtLocation(
		static_cast<EBuildType>(m_context.projectSettings.Get<int>("build_type")),
		destinationFolder,
		p_autoRun
	);
}

namespace
{
	/**
	* Reads the project file as a plain key/value map (Used to write the runtime Game.ini)
	* @param p_path
	*/
	std::map<std::string, std::string> ReadProjectSettingsFile(const std::filesystem::path& p_path)
	{
		std::map<std::string, std::string> settings;

		if (std::ifstream stream{ p_path })
		{
			std::string line;

			while (std::getline(stream, line))
			{
				if (!line.empty() && line.back() == '\r')
				{
					line.pop_back();
				}

				if (line.empty() || line.front() == '[' || line.front() == ';' || line.front() == '#')
				{
					continue;
				}

				const auto separator = line.find('=');

				if (separator == std::string::npos)
				{
					continue;
				}

				auto key = line.substr(0, separator);
				auto value = line.substr(separator + 1);

				while (!key.empty() && (key.back() == ' ' || key.back() == '\t'))
				{
					key.pop_back();
				}

				const auto firstCharacter = value.find_first_not_of(" \t");

				if (firstCharacter != std::string::npos)
				{
					value = value.substr(firstCharacter);
				}

				if (!key.empty())
				{
					settings[key] = value;
				}
			}
		}

		return settings;
	}

	WpCore::BuildSystem::EBuildConfiguration ToBuildConfiguration(WpEditor::Core::EBuildType p_buildType)
	{
		using namespace WpCore::BuildSystem;

		switch (p_buildType)
		{
		case WpEditor::Core::EBuildType::Debug: return EBuildConfiguration::Debug;
		case WpEditor::Core::EBuildType::Publish: return EBuildConfiguration::Publish;
		default: return EBuildConfiguration::Release;
		}
	}
}

void WpEditor::Core::EditorActions::BuildAtLocation(
	EBuildType p_buildType,
	const std::filesystem::path& p_buildPath,
	bool p_autoRun
)
{
	using namespace WpCore::BuildSystem;

	auto* buildTool = GetBuildTool();

	if (!buildTool)
	{
		WPLOG_ERROR("Cannot build: the build tool is not registered.");
		return;
	}

	BuildSettings settings;
	settings.projectName = m_context.projectFile.stem().string();
	settings.executableName = m_context.projectSettings.GetOrDefault("executable_name", std::string{ "Game" });
	settings.configuration = ToBuildConfiguration(p_buildType);
	settings.outputDirectory = p_buildPath;
	settings.projectRoot = m_context.projectFolder;
	settings.projectAssetsPath = m_context.projectAssetsPath;
	settings.engineAssetsPath = m_context.engineAssetsPath;
	settings.binariesPath = std::filesystem::current_path() / "Builder" / GetBuildTypeName(p_buildType);
	settings.binaryName = "WpGame";
	settings.startScene = m_context.projectSettings.GetOrDefault("start_scene", std::string{});
	settings.projectSettings = ReadProjectSettingsFile(m_context.projectFile);

	if (!buildTool->Build(settings, m_context.assetDatabase.get()))
	{
		WpWindowing::Dialogs::MessageBox message(
			"Build Failure",
			"An error occured during the building of your game.\nCheck the console for more information",
			WpWindowing::Dialogs::MessageBox::EMessageType::ERROR,
			WpWindowing::Dialogs::MessageBox::EButtonLayout::OK,
			true
		);

		return;
	}

	WPLOG_INFO("Build succeeded: " + p_buildPath.string());

#if defined(_WIN32)
	if (const std::string windowIconPath = m_context.projectSettings.GetOrDefault("window_icon", std::string{}); !windowIconPath.empty())
	{
		const std::filesystem::path windowIconRealPath{ GetRealPath(windowIconPath) };
		const std::filesystem::path executablePath = p_buildPath / settings.GetExecutableFileName();

		if (!std::filesystem::exists(windowIconRealPath))
		{
			WPLOG_WARNING(std::format("Window icon \"{}\" was not found. Keeping default executable icon.", windowIconRealPath.string()));
		}
		else if (WpRendering::Data::Image iconImage{ windowIconRealPath }; !iconImage || iconImage.isHDR)
		{
			WPLOG_WARNING(std::format("Window icon \"{}\" cannot be used for executable icons. Keeping default executable icon.", windowIconRealPath.string()));
		}
		else
		{
			const size_t iconByteCount = static_cast<size_t>(iconImage.width) * static_cast<size_t>(iconImage.height) * 4u;
			const auto iconBytes = std::span<const uint8_t>{ static_cast<const uint8_t*>(iconImage.data), iconByteCount };

			if (!WpTools::Utils::SystemCalls::SetExecutableIcon(
				executablePath,
				iconBytes,
				static_cast<uint32_t>(iconImage.width),
				static_cast<uint32_t>(iconImage.height)
			))
			{
				WPLOG_WARNING("Failed to apply the executable icon. Keeping default executable icon.");
			}
		}
	}
#endif

	if (p_autoRun)
	{
		const auto executablePath = p_buildPath / settings.GetExecutableFileName();
		WPLOG_INFO(std::format("Launching the game at location: \"{}\"", executablePath.string()));

		if (std::filesystem::exists(executablePath))
		{
			WpTools::Utils::SystemCalls::RunProgram(executablePath.string(), p_buildPath.string());
		}
		else
		{
			WPLOG_ERROR("Failed to start the game: executable not found.");
		}
	}
}

void WpEditor::Core::EditorActions::OpenProfiler()
{
	const auto profilerPath = std::filesystem::current_path() / "Tools" / "tracy-profiler.exe";
	WpTools::Utils::SystemCalls::OpenFile(profilerPath.string());
}

void WpEditor::Core::EditorActions::DelayAction(std::function<void()> p_action, uint32_t p_frames)
{
	m_delayedActions.emplace_back(p_frames + 1, p_action);
}

void WpEditor::Core::EditorActions::ExecuteDelayedActions()
{
	std::for_each(m_delayedActions.begin(), m_delayedActions.end(), [](std::pair<uint32_t, std::function<void()>> & p_element)
	{
		--p_element.first;

		if (p_element.first == 0)
			p_element.second();
	});

	m_delayedActions.erase(std::remove_if(m_delayedActions.begin(), m_delayedActions.end(), [](std::pair<uint32_t, std::function<void()>> & p_element)
	{
		return p_element.first == 0;
	}), m_delayedActions.end());
}

WpEditor::Core::Context& WpEditor::Core::EditorActions::GetContext()
{
	return m_context;
}

void WpEditor::Core::EditorActions::SetToolHost(EditorToolHost* p_toolHost)
{
	m_toolHost = p_toolHost;
}

WpEditor::Core::Tools::BuildTool* WpEditor::Core::EditorActions::GetBuildTool()
{
	return m_toolHost
		? m_toolHost->tools.GetToolAs<Tools::BuildTool>(std::string{ Tools::BuildTool::kToolName })
		: nullptr;
}

bool WpEditor::Core::EditorActions::SaveEditorLayout()
{
	if (!m_toolHost || !m_toolHost->layouts.IsInitialized())
	{
		return false;
	}

	const bool saved = m_toolHost->layouts.SaveLayout(m_toolHost->layouts.GetCurrentLayoutName());

	WPLOG_INFO(saved ? "Editor layout saved." : "Failed to save the editor layout.");

	return saved;
}

bool WpEditor::Core::EditorActions::ReloadEditorLayout()
{
	if (!m_toolHost || !m_toolHost->layouts.IsInitialized())
	{
		return false;
	}

	const bool loaded = m_toolHost->layouts.LoadLayout(m_toolHost->layouts.GetCurrentLayoutName());

	WPLOG_INFO(loaded ? "Editor layout restored." : "Failed to restore the editor layout.");

	return loaded;
}

bool WpEditor::Core::EditorActions::ResetEditorLayoutToDefault()
{
	if (!m_toolHost || !m_toolHost->layouts.IsInitialized())
	{
		return false;
	}

	const bool reset = m_toolHost->layouts.ResetToDefaultLayout();

	WPLOG_INFO(reset ? "Editor layout reset to default." : "Failed to reset the editor layout.");

	return reset;
}

WpEditor::Core::PanelsManager& WpEditor::Core::EditorActions::GetPanelsManager()
{
	return m_panelsManager;
}

void WpEditor::Core::EditorActions::SetActorSpawnAtOrigin(bool p_value)
{
	if (p_value)
		m_actorSpawnMode = EActorSpawnMode::ORIGIN;
	else
		m_actorSpawnMode = EActorSpawnMode::FRONT;
}

void WpEditor::Core::EditorActions::SetActorSpawnMode(EActorSpawnMode p_value)
{
	m_actorSpawnMode = p_value;
}

void WpEditor::Core::EditorActions::ResetLayout()
{
	DelayAction([this]() {
		m_context.uiManager->ResetLayout(
			(std::filesystem::current_path() / "Config" / "layout.ini").string()
		);
	});
}

void WpEditor::Core::EditorActions::SetSceneViewCameraSpeed(int p_speed)
{
	EDITOR_PANEL(Panels::SceneView, "Scene View").GetCameraController().SetSpeed((float)p_speed);
}

int WpEditor::Core::EditorActions::GetSceneViewCameraSpeed()
{
	return (int)EDITOR_PANEL(Panels::SceneView, "Scene View").GetCameraController().GetSpeed();
}

void WpEditor::Core::EditorActions::SetAssetViewCameraSpeed(int p_speed)
{
	EDITOR_PANEL(Panels::AssetView, "Asset View").GetCameraController().SetSpeed((float)p_speed);
}

int WpEditor::Core::EditorActions::GetAssetViewCameraSpeed()
{
	return (int)EDITOR_PANEL(Panels::AssetView, "Asset View").GetCameraController().GetSpeed();
}

void WpEditor::Core::EditorActions::ResetSceneViewCameraPosition()
{
	EDITOR_PANEL(Panels::SceneView, "Scene View").ResetCameraTransform();
}

void WpEditor::Core::EditorActions::ResetAssetViewCameraPosition()
{
	EDITOR_PANEL(Panels::AssetView, "Asset View").ResetCameraTransform();
}

WpEditor::Core::EditorActions::EEditorMode WpEditor::Core::EditorActions::GetCurrentEditorMode() const
{
	return m_editorMode;
}

void WpEditor::Core::EditorActions::SetEditorMode(EEditorMode p_newEditorMode)
{
	m_editorMode = p_newEditorMode;
	EditorModeChangedEvent.Invoke(m_editorMode);

	if (m_toolHost)
	{
		m_toolHost->events.Publish(PlayModeEvent{ m_editorMode != EEditorMode::EDIT });
	}
}

void WpEditor::Core::EditorActions::StartPlaying()
{
	if (m_editorMode == EEditorMode::EDIT)
	{
		auto* currentScene = m_context.sceneManager.GetCurrentScene();

		if (!currentScene)
		{
			return;
		}

		m_context.scriptEngine->Reload();
		EDITOR_PANEL(Panels::Inspector, "Inspector").Refresh();

		if (m_context.scriptEngine->IsOk())
		{
			/* Snapshot of the authored scene, taken BEFORE anything reacts to PlayEvent:
			 * stopping play reloads it, so everything that happened during play (moved
			 * actors, spawned actors, edited components, run behaviours) is discarded */
			m_sceneBackup = std::make_unique<tinyxml2::XMLDocument>();
			tinyxml2::XMLNode* node = m_sceneBackup->NewElement("root");
			m_sceneBackup->InsertFirstChild(node);
			currentScene->OnSerialize(*m_sceneBackup, node);

			PlayEvent.Invoke();

			m_panelsManager.GetPanelAs<WpEditor::Panels::GameView>("Game View").Focus();
			currentScene->Play();
			SetEditorMode(EEditorMode::PLAY);
		}
	}
	else
	{
		/* Coming back from PAUSE: the scene was paused, not reloaded */
		if (auto* currentScene = m_context.sceneManager.GetCurrentScene())
		{
			currentScene->Resume();
		}

		m_context.audioEngine->Unsuspend();
		SetEditorMode(EEditorMode::PLAY);
	}
}

void WpEditor::Core::EditorActions::PauseGame()
{
	/* Paused at the scene level too: the editor stops driving the frame in PAUSE mode, but
	 * the scene state has to say the same thing for anything else that reads it */
	if (auto* currentScene = m_context.sceneManager.GetCurrentScene())
	{
		currentScene->Pause();
	}

	SetEditorMode(EEditorMode::PAUSE);
	m_context.audioEngine->Suspend();
}

void WpEditor::Core::EditorActions::StopPlaying()
{
	if (m_editorMode != EEditorMode::EDIT)
	{
		m_context.window->SetCursorMode(WpWindowing::Cursor::ECursorMode::NORMAL);
		SetEditorMode(EEditorMode::EDIT);
		bool loadedFromDisk = m_context.sceneManager.IsCurrentSceneLoadedFromDisk();
		std::string sceneSourcePath = m_context.sceneManager.GetCurrentSceneSourcePath();

		int64_t focusedActorID = -1;

		if (auto targetActor = EDITOR_PANEL(Panels::Inspector, "Inspector").GetTargetActor())
			focusedActorID = targetActor->GetID();

		WPASSERT(m_sceneBackup.operator bool(), "No scene backup to restore");

		if (!m_sceneBackup)
		{
			return;
		}

		m_context.sceneManager.LoadSceneFromMemory(*m_sceneBackup);
		if (loadedFromDisk)
			m_context.sceneManager.StoreCurrentSceneSourcePath(sceneSourcePath); // To bo able to save or reload the scene whereas the scene is loaded from memory (Supposed to have no path)
		m_sceneBackup.reset();
		EDITOR_PANEL(Panels::SceneView, "Scene View").Focus();

		if (auto* currentScene = m_context.sceneManager.GetCurrentScene())
		{
			if (auto actorInstance = currentScene->FindActorByID(focusedActorID))
				EDITOR_PANEL(Panels::Inspector, "Inspector").FocusActor(*actorInstance);
		}
	}
}

void WpEditor::Core::EditorActions::NextFrame()
{
	if (m_editorMode == EEditorMode::PLAY || m_editorMode == EEditorMode::PAUSE)
	{
		/* The paused scene has to be resumed for the frame that is about to be simulated;
		 * Editor::UpdatePlayMode pauses it again when the frame is over */
		if (auto* currentScene = m_context.sceneManager.GetCurrentScene())
		{
			currentScene->Resume();
		}

		SetEditorMode(EEditorMode::FRAME_BY_FRAME);
	}
}

void WpEditor::Core::EditorActions::SetGizmoOperation(WpEditor::Core::EGizmoOperation p_operation)
{
	auto& sceneView = m_panelsManager.GetPanelAs<WpEditor::Panels::SceneView>("Scene View");
	sceneView.SetGizmoOperation(p_operation);
}

WpEditor::Core::EGizmoOperation WpEditor::Core::EditorActions::GetGizmoOperation() const
{
	auto& sceneView = m_panelsManager.GetPanelAs<WpEditor::Panels::SceneView>("Scene View");
	return sceneView.GetGizmoOperation();
}

WpMaths::FVector3 WpEditor::Core::EditorActions::CalculateActorSpawnPoint(float p_distanceToCamera)
{
	auto& sceneView = m_panelsManager.GetPanelAs<WpEditor::Panels::SceneView>("Scene View");

	if (auto camera = sceneView.GetCamera())
	{
		return camera->GetPosition() + camera->transform->GetWorldForward() * p_distanceToCamera;
	}

	return WpMaths::FVector3::Zero;
}

WpCore::ECS::Actor & WpEditor::Core::EditorActions::CreateEmptyActor(bool p_focusOnCreation, WpCore::ECS::Actor* p_parent, const std::string& p_name)
{
    const auto currentScene = m_context.sceneManager.GetCurrentScene();
	auto& instance = p_name.empty() ? currentScene->CreateActor() : currentScene->CreateActor(p_name);

	if (p_parent)
		instance.SetParent(*p_parent);

	if (m_actorSpawnMode == EActorSpawnMode::FRONT)
		instance.transform.SetLocalPosition(CalculateActorSpawnPoint(10.0f));

	if (p_focusOnCreation)
		SelectActor(instance);

	return instance;
}

WpCore::ECS::Actor & WpEditor::Core::EditorActions::CreateActorWithModel(const std::string& p_path, bool p_focusOnCreation, WpCore::ECS::Actor* p_parent, const std::string& p_name)
{
	auto& instance = CreateEmptyActor(false, p_parent, p_name);

	auto& modelRenderer = instance.AddComponent<WpCore::ECS::Components::CModelRenderer>();

	const auto model = m_context.modelManager[p_path];
	if (model)
	{
		modelRenderer.SetModel(model);
	}

	auto& materialRenderer = instance.AddComponent<WpCore::ECS::Components::CMaterialRenderer>();
	const auto defaultMaterial = m_context.materialManager[std::string{ kDefaultMaterialPath }];
	if (model)
	{
		materialRenderer.FillWithEmbeddedMaterials(true, defaultMaterial);
	}
	else if (defaultMaterial)
	{
		materialRenderer.FillWithMaterial(*defaultMaterial);
	}

	if (p_focusOnCreation)
		SelectActor(instance);

	return instance;
}

bool WpEditor::Core::EditorActions::DestroyActor(WpCore::ECS::Actor & p_actor)
{
	/* Through the scene, not MarkAsDestroy directly: the scene validates that the actor is
	 * really one of its own and owns the single destruction route */
	auto currentScene = m_context.sceneManager.GetCurrentScene();

	return currentScene && currentScene->DestroyActor(p_actor);
}

std::string FindDuplicatedActorUniqueName(WpCore::ECS::Actor& p_duplicated, WpCore::ECS::Actor& p_newActor, WpCore::SceneSystem::Scene& p_scene)
{
    const auto parent = p_newActor.GetParent();
    const auto adjacentActors = parent ? parent->GetChildren() : p_scene.GetActors();

    auto availabilityChecker = [&parent, &adjacentActors](std::string target) -> bool
    {
        const auto isActorNameTaken = [&target, parent](auto actor) { return (parent || !actor->GetParent()) && actor->GetName() == target; };
        return std::find_if(adjacentActors.begin(), adjacentActors.end(), isActorNameTaken) == adjacentActors.end();
    };

    return WpTools::Utils::String::GenerateUnique(p_duplicated.GetName(), availabilityChecker);
}

void WpEditor::Core::EditorActions::DuplicateActor
(
	WpCore::ECS::Actor& p_toDuplicate,
	WpCore::ECS::Actor* p_forcedParent,
	bool p_focus,
	bool p_keepSourceParentIfNoForcedParent
)
{
	tinyxml2::XMLDocument doc;
	tinyxml2::XMLNode* actorsRoot = doc.NewElement("actors");
	p_toDuplicate.OnSerialize(doc, actorsRoot);
	auto& newActor = CreateEmptyActor(false);
	int64_t idToUse = newActor.GetID();
	uint64_t guidToUse = newActor.GetGUID();
	tinyxml2::XMLElement* currentActor = actorsRoot->FirstChildElement("actor");
	newActor.OnDeserialize(doc, currentActor);
	
	newActor.SetID(idToUse);
	newActor.SetGUID(guidToUse);
	auto currentScene = m_context.sceneManager.GetCurrentScene();

	if (p_forcedParent)
	{
		newActor.SetParent(*p_forcedParent);
	}
	else if (p_keepSourceParentIfNoForcedParent && newActor.GetParentID() > 0)
	{
		if (auto found = currentScene->FindActorByID(newActor.GetParentID()); found)
		{
			newActor.SetParent(*found);
		}
	}

	if (p_focus || !p_forcedParent)
	{
		const auto uniqueName = FindDuplicatedActorUniqueName(p_toDuplicate, newActor, *currentScene);
		newActor.SetName(uniqueName);
	}

	if (p_focus)
	{
		SelectActor(newActor);
	}

	for (auto& child : p_toDuplicate.GetChildren())
		DuplicateActor(*child, &newActor, false);
}

void WpEditor::Core::EditorActions::SaveActorAsPrefab(WpCore::ECS::Actor& p_actor, const std::string& p_path)
{
	if (!WpCore::SceneSystem::PrefabOperations::SaveToFile(p_actor, p_path))
	{
		WPLOG_ERROR("Failed to save prefab to: " + p_path);
		return;
	}

	const std::string prefabSourcePath = GetResourcePath(p_path);
	WpCore::SceneSystem::PrefabOperations::SetRootPrefabSourceAndNormalizeChildren(p_actor, prefabSourcePath);

	WPLOG_INFO("Prefab saved to: " + p_path);
}

WpCore::ECS::Actor* WpEditor::Core::EditorActions::InstantiatePrefab(const std::string& p_path)
{
	auto* currentScene = m_context.sceneManager.GetCurrentScene();
	if (!currentScene)
		return nullptr;

	const std::filesystem::path realPath = GetRealPath(p_path);
	const bool isEnginePrefab = !p_path.empty() && p_path.front() == ':';
	return currentScene->InstantiatePrefab(GetResourcePath(realPath.string(), isEnginePrefab));
}

bool WpEditor::Core::EditorActions::ApplyActorToPrefab(WpCore::ECS::Actor& p_actor)
{
	auto* prefabInstanceRoot = ResolvePrefabInstanceRoot(p_actor);
	if (!prefabInstanceRoot)
	{
		WPLOG_ERROR("Cannot apply actor \"" + p_actor.GetName() + "\" to prefab: no source instance.");
		return false;
	}

	if (!prefabInstanceRoot->IsPrefabInstance())
	{
		WPLOG_ERROR("Cannot apply actor \"" + p_actor.GetName() + "\" to prefab: this hierarchy has no prefab source.");
		return false;
	}

	const std::string realPath = GetRealPath(prefabInstanceRoot->GetPrefabSource());

	if (!WpCore::SceneSystem::PrefabOperations::SaveToFile(*prefabInstanceRoot, realPath))
	{
		WPLOG_ERROR("Failed to apply actor \"" + p_actor.GetName() + "\" to prefab: " + realPath);
		return false;
	}

	/* The prefab now contains the instance content: instances are no longer overridden */
	WpCore::SceneSystem::PrefabOperations::SetRootPrefabSourceAndNormalizeChildren(
		*prefabInstanceRoot,
		prefabInstanceRoot->GetPrefabSource()
	);

	std::vector<WpCore::ECS::Actor*> instanceActors{ prefabInstanceRoot };
	prefabInstanceRoot->ForEachChildRecursive([&instanceActors](WpCore::ECS::Actor& p_child) {
		instanceActors.push_back(&p_child);
	});

	for (auto* actor : instanceActors)
	{
		actor->ClearPrefabOverrides();
	}

	WPLOG_INFO("Applied \"" + p_actor.GetName() + "\" to prefab: " + realPath);

	return true;
}

bool WpEditor::Core::EditorActions::RevertActorToPrefab(WpCore::ECS::Actor& p_actor)
{
	auto* prefabInstanceRoot = ResolvePrefabInstanceRoot(p_actor);
	if (!prefabInstanceRoot)
	{
		WPLOG_ERROR("Cannot revert actor \"" + p_actor.GetName() + "\" to prefab: no source instance.");
		return false;
	}

	/* Reverting means dropping every instance override, then reconciling
	   the hierarchy with the prefab asset (Content, structure and names). */
	std::vector<WpCore::ECS::Actor*> instanceActors{ prefabInstanceRoot };
	prefabInstanceRoot->ForEachChildRecursive([&instanceActors](WpCore::ECS::Actor& p_child) {
		instanceActors.push_back(&p_child);
	});

	for (auto* actor : instanceActors)
	{
		actor->ClearPrefabOverrides();
	}

	WpCore::SceneSystem::PrefabOperations::PrefabSyncOptions options;
	options.createActor = [this]() -> WpCore::ECS::Actor& { return CreateEmptyActor(false); };
	options.destroyActor = [](WpCore::ECS::Actor& p_obsolete) { p_obsolete.MarkAsDestroy(); };

	const size_t changes = WpCore::SceneSystem::PrefabOperations::SynchronizeInstance(*prefabInstanceRoot, options);

	WPLOG_INFO(
		"Reverted \"" + prefabInstanceRoot->GetName() + "\" to prefab \"" +
		prefabInstanceRoot->GetPrefabSource() + "\" (" + std::to_string(changes) + " change(s))."
	);

	SelectActor(*prefabInstanceRoot);

	return true;
}

void WpEditor::Core::EditorActions::CopyActor(WpCore::ECS::Actor& p_actor)
{
	m_context.copyBuffer = Context::ActorCopyBuffer{
		.guid = p_actor.GetGUID()
	};
}

void WpEditor::Core::EditorActions::PasteActor(WpCore::ECS::Actor* p_parent)
{
	const auto actorCopyBuffer = std::get_if<Context::ActorCopyBuffer>(&m_context.copyBuffer);
	if (!actorCopyBuffer)
	{
		return;
	}

	const auto currentScene = m_context.sceneManager.GetCurrentScene();
	if (!currentScene)
	{
		return;
	}

	if (const auto copiedActor = currentScene->FindActorByGUID(actorCopyBuffer->guid))
	{
		auto* destinationParent = p_parent;

		// Pasted actors are always inserted next to the target actor (same parent),
		// never as children.
		if (destinationParent)
		{
			destinationParent = destinationParent->GetParent();
		}

		DuplicateActor(*copiedActor, destinationParent, true, false);
	}
}

void WpEditor::Core::EditorActions::SelectActor(WpCore::ECS::Actor& p_target)
{
	EDITOR_PANEL(Panels::Inspector, "Inspector").FocusActor(p_target);

	if (m_toolHost)
	{
		m_toolHost->events.Publish(SelectionChangedEvent{ &p_target });
	}
}

void WpEditor::Core::EditorActions::UnselectActor()
{
	EDITOR_PANEL(Panels::Inspector, "Inspector").UnFocus();
}

bool WpEditor::Core::EditorActions::IsAnyActorSelected() const
{
	return EDITOR_PANEL(Panels::Inspector, "Inspector").GetTargetActor().has_value();
}

WpCore::ECS::Actor& WpEditor::Core::EditorActions::GetSelectedActor() const
{
	return EDITOR_PANEL(Panels::Inspector, "Inspector").GetTargetActor().value();
}

void WpEditor::Core::EditorActions::MoveToTarget(WpCore::ECS::Actor& p_target)
{
	EDITOR_PANEL(Panels::SceneView, "Scene View").GetCameraController().MoveToTarget(p_target);
}

void WpEditor::Core::EditorActions::CompileShaders()
{
	for (const auto shader : m_context.shaderManager.GetResources() | std::views::values)
	{
		if (shader)
		{
			CompileShader(shader->path);
		}
	}
}

void WpEditor::Core::EditorActions::CompileShader(WpRendering::Resources::Shader& p_shader)
{
	CompileShader(p_shader.path);
}

void WpEditor::Core::EditorActions::CompileShader(const std::filesystem::path& p_shaderPath)
{
	using namespace WpRendering::Resources::Loaders;

	const auto previousLoggingSettings = ShaderLoader::GetLoggingSettings();
	auto newLoggingSettings = previousLoggingSettings;
	newLoggingSettings.summary = true; // Force enable summary logging
	ShaderLoader::SetLoggingSettings(newLoggingSettings);
	WpRendering::Resources::Shader* compiledShader = nullptr;

	if (m_context.shaderManager.IsResourceRegistered(p_shaderPath))
	{
		compiledShader = m_context.shaderManager[p_shaderPath];

		if (compiledShader)
		{
			m_context.shaderManager.ReloadResource(compiledShader, GetRealPath(compiledShader->path));
		}
	}
	else
	{
		compiledShader = m_context.shaderManager.LoadResource(p_shaderPath);
	}

	ShaderLoader::SetLoggingSettings(previousLoggingSettings);

	if (compiledShader)
	{
		RefreshMaterialsUsingShader(m_context.materialManager, *compiledShader);
		RefreshMaterialEditorIfTargetUsesShader(*compiledShader);
	}
}

void WpEditor::Core::EditorActions::SaveMaterials()
{
	for (const auto material : m_context.materialManager.GetResources() | std::views::values)
	{
		if (!material)
		{
			continue;
		}

		if (WpRendering::Resources::Parsers::ParseEmbeddedAssetPath(material->path))
		{
			continue;
		}

		WpCore::Resources::Loaders::MaterialLoader::Save(*material, GetRealPath(material->path));
	}
}

void WpEditor::Core::EditorActions::RegenerateScriptingProjectFiles()
{
	if (m_context.scriptEngine->CreateProjectFiles(m_context.projectFolder, true))
	{
		WPLOG_INFO("Lua symbol regenerated (.luarc.json created)");
	}
	else
	{
		WPLOG_ERROR("Failed to regenerate lua symbols (.luarc.json failed to create)");
	}
}

bool WpEditor::Core::EditorActions::OpenInCodeEditor(const std::filesystem::path& p_path, WpTools::Utils::OptRef<const std::filesystem::path> p_workdir)
{
	std::string command = WpEditor::Settings::EditorSettings::CodeEditorCommand.Get();
	if (!command.empty())
	{
		auto preferredPath = p_path;
		preferredPath.make_preferred();

		if (command.find("{path}") == std::string::npos)
		{
			WPLOG_ERROR("Failed to open in code editor, missing {path} in custom command.");
			return false;
		}

		auto preferredWorkdir = p_workdir ? p_workdir.value() : m_context.projectFolder;
		preferredWorkdir.make_preferred();

		// Tokenise the configured command into an argv vector (double quotes
		// group words and are removed) and substitute {path}/{workdir}
		// inside each token. The program is then executed directly, without
		// a shell, so paths containing spaces or shell metacharacters are
		// passed verbatim instead of being interpreted by cmd.exe/sh.
		std::vector<std::string> tokens;
		{
			std::string token;
			bool inQuotes = false;
			bool tokenStarted = false;
			const auto flush = [&]()
			{
				if (!tokenStarted)
					return;
				WpTools::Utils::String::ReplaceAll(token, "{workdir}", preferredWorkdir.string());
				WpTools::Utils::String::ReplaceAll(token, "{path}", preferredPath.string());
				tokens.push_back(std::move(token));
				token.clear();
				tokenStarted = false;
			};

			for (const char c : command)
			{
				if (c == '"')
				{
					inQuotes = !inQuotes;
					tokenStarted = true;
				}
				else if ((c == ' ' || c == '\t') && !inQuotes)
				{
					flush();
				}
				else
				{
					token += c;
					tokenStarted = true;
				}
			}
			flush();
		}

		if (tokens.empty() || !WpTools::Utils::SystemCalls::ExecuteProgram(tokens.front(),
			std::vector<std::string>(tokens.begin() + 1, tokens.end())))
		{
			WPLOG_ERROR(std::format("Failed to open in code editor using command: \"{}\"", command));
			return false;
		}
	}
	else
	{
		WPLOG_ERROR("No command provided to open in code editor.");
		return false;
	}

	return true;
}

bool WpEditor::Core::EditorActions::ImportAsset(const std::string& p_initialDestinationDirectory)
{
	using namespace WpWindowing::Dialogs;

	std::string modelFormats = "*.fbx;*.obj;*.glb;*.vrm;";
	std::string textureFormats = "*.png;*.jpeg;*.jpg;*.tga;*.hdr;";
	std::string shaderFormats = "*.wpfx;";
	std::string shaderPartFormats = "*.wpfxh;";
	std::string soundFormats = "*.mp3;*.ogg;*.wav;";
	std::string scriptFormats = "*.lua;";

	OpenFileDialog selectAssetDialog("Select an asset to import");
	selectAssetDialog.AddFileType("Any supported format", modelFormats + textureFormats + shaderFormats + shaderPartFormats + soundFormats + scriptFormats);
	selectAssetDialog.AddFileType("Model (.fbx, .obj, .glb, .vrm)", modelFormats);
	selectAssetDialog.AddFileType("Texture (.png, .jpeg, .jpg, .tga, .hdr)", textureFormats);
	selectAssetDialog.AddFileType("Shader (.wpfx)", shaderFormats);
	selectAssetDialog.AddFileType("Shader Parts (.wpfxh)", shaderPartFormats);
	selectAssetDialog.AddFileType("Sound (.mp3, .ogg, .wav)", soundFormats);
	selectAssetDialog.AddFileType("Script (.lua)", scriptFormats);
	selectAssetDialog.Show();

	if (selectAssetDialog.HasSucceeded())
	{
		std::string source = selectAssetDialog.GetSelectedFilePath();
		std::string extension = '.' + WpTools::Utils::PathParser::GetExtension(source);
		std::string filename = selectAssetDialog.GetSelectedFileName();

		SaveFileDialog saveLocationDialog("Where to import?");
		saveLocationDialog.SetInitialDirectory(p_initialDestinationDirectory);
		saveLocationDialog.SetInitialFilename(filename);
		saveLocationDialog.DefineExtension(extension, extension);
		saveLocationDialog.Show();

		if (saveLocationDialog.HasSucceeded())
		{
			std::string destination = saveLocationDialog.GetSelectedFilePath();

			if (!std::filesystem::exists(destination) || MessageBox("File already exists", "The destination you have selected already exists, importing this file will erase the previous file content, are you sure about that?", MessageBox::EMessageType::WARNING, MessageBox::EButtonLayout::OK_CANCEL).GetUserAction() == MessageBox::EUserAction::OK)
			{
				std::filesystem::copy(source, destination, std::filesystem::copy_options::overwrite_existing);
				WPLOG_INFO("Asset \"" + destination + "\" imported");
				return true;
			}
		}
	}

	return false;
}

std::string WpEditor::Core::EditorActions::CreateScript(const std::string& p_initialDirectory, const std::string& p_initialName)
{
	using namespace WpWindowing::Dialogs;

	const std::string extension = m_context.scriptEngine->GetDefaultExtension();

	SaveFileDialog dialog("Create Script");
	dialog.SetInitialDirectory(p_initialDirectory);
	dialog.SetInitialFilename(p_initialName);
	dialog.DefineExtension("Script", extension);
	dialog.Show(
		EExplorerFlags::DONTADDTORECENT |
		EExplorerFlags::PATHMUSTEXIST   |
		EExplorerFlags::HIDEREADONLY    |
		EExplorerFlags::NOCHANGEDIR
	);

	if (!dialog.HasSucceeded())
		return {};

	const std::string destination = dialog.GetSelectedFilePath();

	if (!std::filesystem::exists(destination))
	{
		const std::string scriptName = std::filesystem::path{ destination }.stem().string();
		const std::string fileContent = m_context.scriptEngine->GetDefaultScriptContent(scriptName);

		std::ofstream outfile(destination);
		outfile << fileContent << std::endl;

		EDITOR_PANEL(Panels::AssetBrowser, "Asset Browser").Refresh();
	}

	return destination;
}

bool WpEditor::Core::EditorActions::ImportAssetAtLocation(const std::string& p_destination)
{
	using namespace WpWindowing::Dialogs;

	std::string modelFormats = "*.fbx;*.obj;*.glb;*.vrm;";
	std::string textureFormats = "*.png;*.jpeg;*.jpg;*.tga;*.hdr;";
	std::string shaderFormats = "*.wpfx;";
	std::string shaderPartFormats = "*.wpfxh;";
	std::string soundFormats = "*.mp3;*.ogg;*.wav;";
	std::string scriptFormats = "*.lua;";

	OpenFileDialog selectAssetDialog("Select an asset to import");
	selectAssetDialog.AddFileType("Any supported format", modelFormats + textureFormats + shaderFormats + soundFormats + scriptFormats);
	selectAssetDialog.AddFileType("Model (.fbx, .obj, .glb, .vrm)", modelFormats);
	selectAssetDialog.AddFileType("Texture (.png, .jpeg, .jpg, .tga, .hdr)", textureFormats);
	selectAssetDialog.AddFileType("Shader (.wpfx)", shaderFormats);
	selectAssetDialog.AddFileType("Shader Parts (.wpfxh)", shaderPartFormats);
	selectAssetDialog.AddFileType("Sound (.mp3, .ogg, .wav)", soundFormats);
	selectAssetDialog.AddFileType("Script (.lua)", scriptFormats);
	selectAssetDialog.Show();

	if (selectAssetDialog.HasSucceeded())
	{
		std::string source = selectAssetDialog.GetSelectedFilePath();
		std::string destination = (std::filesystem::path{ p_destination } / selectAssetDialog.GetSelectedFileName()).string();

		if (!std::filesystem::exists(destination) || MessageBox("File already exists", "The destination you have selected already exists, importing this file will erase the previous file content, are you sure about that?", MessageBox::EMessageType::WARNING, MessageBox::EButtonLayout::OK_CANCEL).GetUserAction() == MessageBox::EUserAction::OK)
		{
			std::filesystem::copy(source, destination, std::filesystem::copy_options::overwrite_existing);
			WPLOG_INFO("Asset \"" + destination + "\" imported");
			return true;
		}
	}

	return false;
}

std::string WpEditor::Core::EditorActions::GetRealPath(const std::string& p_path)
{
	return WpTools::Utils::PathParser::GetRealPath(
		std::filesystem::path{ p_path },
		m_context.engineAssetsPath,
		m_context.projectAssetsPath
	).string();
}

std::string WpEditor::Core::EditorActions::GetResourcePath(const std::string& p_path, bool p_isFromEngine)
{
	// Normalize to forward slashes so the comparison works regardless of whether
	// the caller or the stored context paths use POSIX or Windows separators.
	std::string result = std::filesystem::path(p_path).generic_string();
	const std::string contextPath = (p_isFromEngine ? m_context.engineAssetsPath : m_context.projectAssetsPath).generic_string();

	if (WpTools::Utils::String::Replace(result, contextPath, ""))
	{
		if (result.starts_with('/'))
		{
			result = result.substr(1);
		}

		if (p_isFromEngine)
		{
			result = ':' + result;
		}
	}

	return result;
}

std::string WpEditor::Core::EditorActions::GetScriptPath(const std::string& p_path)
{
	// Normalize to forward slashes so the comparison works regardless of separator style.
	std::string result = std::filesystem::path(p_path).generic_string();
	const std::string contextPath = m_context.projectAssetsPath.generic_string();

	WpTools::Utils::String::Replace(result, contextPath, "");

	if (result.starts_with('/'))
	{
		result = result.substr(1);
	}

	return result;
}

void WpEditor::Core::EditorActions::PropagateFolderRename(std::string p_previousName, std::string p_newName)
{
	p_previousName = WpTools::Utils::PathParser::MakeNonWindowsStyle(p_previousName);
	p_newName = WpTools::Utils::PathParser::MakeNonWindowsStyle(p_newName);

	for (auto& p : std::filesystem::recursive_directory_iterator(p_newName))
	{
		if (!p.is_directory())
		{
			std::string newFileName = WpTools::Utils::PathParser::MakeNonWindowsStyle(p.path().string());
			std::string previousFileName;

			for (char c : newFileName)
			{
				previousFileName += c;
				if (previousFileName == p_newName)
					previousFileName = p_previousName;
			}

			PropagateFileRename(
				WpTools::Utils::PathParser::MakeWindowsStyle(previousFileName),
				WpTools::Utils::PathParser::MakeWindowsStyle(newFileName)
			);
		}
	}
}

void WpEditor::Core::EditorActions::PropagateFolderDestruction(std::string p_folderPath)
{
	for (auto& p : std::filesystem::recursive_directory_iterator(p_folderPath))
	{
		if (!p.is_directory())
		{
			PropagateFileRename(WpTools::Utils::PathParser::MakeNonWindowsStyle(p.path().string()), "?");
		}
	}
}

void WpEditor::Core::EditorActions::MigrateScripts()
{
	const auto legacyScriptsPath = m_context.projectFolder / "Scripts";

	if (!std::filesystem::exists(legacyScriptsPath) || !std::filesystem::is_directory(legacyScriptsPath))
	{
		return;
	}

	using namespace WpWindowing::Dialogs;

	MessageBox message(
		"Legacy Scripts/ folder detected",
		"A \"Scripts/\" folder was found in your project directory.\n\n"
		"Scripts are now stored inside \"Assets/\" and support subdirectories.\n\n"
		"Would you like to migrate your scripts to \"Assets/Scripts/\"?\n"
		"All scene files referencing these scripts will be updated automatically.\n\n"
		"Note that any script already present in Assets/Scripts/ with the same name as a script in Scripts/ will be overridden.",
		MessageBox::EMessageType::WARNING,
		MessageBox::EButtonLayout::YES_NO,
		true
	);

	if (message.GetUserAction() != MessageBox::EUserAction::YES)
	{
		return;
	}

	const auto targetPath = m_context.projectAssetsPath / "Scripts";
	std::vector<std::filesystem::path> migratedScriptNames;

	for (const auto& entry : std::filesystem::recursive_directory_iterator(legacyScriptsPath))
	{
		if (!entry.is_directory())
		{
			if (WpTools::Utils::PathParser::GetFileType(entry.path().string()) == WpTools::Utils::PathParser::EFileType::SCRIPT)
			{
				migratedScriptNames.push_back(entry.path().filename());
			}
		}
	}

	std::error_code err;

	if (!std::filesystem::exists(targetPath))
	{
		std::filesystem::rename(legacyScriptsPath, targetPath, err);
	}
	else if (std::filesystem::is_directory(targetPath))
	{
		std::filesystem::create_directories(targetPath, err);

		if (!err)
		{
			for (const auto& entry : std::filesystem::recursive_directory_iterator(legacyScriptsPath))
			{
				const auto destination = targetPath / entry.path().lexically_relative(legacyScriptsPath);

				if (entry.is_directory())
				{
					std::filesystem::create_directories(destination, err);
				}
				else
				{
					std::filesystem::create_directories(destination.parent_path(), err);

					if (!err)
					{
						std::filesystem::copy_file(entry.path(), destination, std::filesystem::copy_options::overwrite_existing, err);
					}
				}

				if (err)
				{
					break;
				}
			}
		}

		if (!err)
		{
			std::filesystem::remove_all(legacyScriptsPath, err);
		}
	}
	else
	{
		WPLOG_ERROR("Failed to migrate Scripts/ folder: Assets/Scripts exists but is not a directory.");
		return;
	}

	if (err)
	{
		WPLOG_ERROR("Failed to migrate Scripts/ folder: " + err.message());
		return;
	}

	WPLOG_INFO("Scripts/ folder migrated to Assets/Scripts/");

	// Update all scene files: replace old behaviour type (just the stem) with the new relative path
	for (const auto& scriptName : migratedScriptNames)
	{
		const auto stem = scriptName.stem().string();
		const auto newRelPath = (std::filesystem::path("Scripts") / scriptName).generic_string();

		PropagateFileRenameThroughSavedFilesOfType(stem, newRelPath, WpTools::Utils::PathParser::EFileType::SCENE);
		PropagateFileRenameThroughSavedFilesOfType(stem, newRelPath, WpTools::Utils::PathParser::EFileType::PREFAB);
	}

	WPLOG_INFO("Scene files updated with new script paths");
}

void WpEditor::Core::EditorActions::PropagateFileRename(std::string p_previousName, std::string p_newName)
{
	p_previousName = GetResourcePath(p_previousName);
	p_newName = GetResourcePath(p_newName);

	if (p_newName != "?")
	{
		/* If not a real rename is asked (Not delete) */

		if (WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ModelManager>().MoveResource(p_previousName, p_newName))
		{
			WpRendering::Resources::Model* resource = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ModelManager>()[p_newName];
			const_cast<std::string&>(resource->path) = p_newName;
		}

		if (WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::TextureManager>().MoveResource(p_previousName, p_newName))
		{
			WpRendering::Resources::Texture* resource = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::TextureManager>()[p_newName];
			const_cast<std::string&>(resource->path) = p_newName;
		}

		if (WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ShaderManager>().MoveResource(p_previousName, p_newName))
		{
			WpRendering::Resources::Shader* resource = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ShaderManager>()[p_newName];
			const_cast<std::string&>(resource->path) = p_newName;
		}

		if (WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::MaterialManager>().MoveResource(p_previousName, p_newName))
		{
			WpCore::Resources::Material* resource = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::MaterialManager>()[p_newName];
			const_cast<std::string&>(resource->path) = p_newName;
		}

		if (WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::SoundManager>().MoveResource(p_previousName, p_newName))
		{
			WpAudio::Resources::Sound* resource = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::SoundManager>()[p_newName];
			const_cast<std::string&>(resource->path) = p_newName;
		}

		if (WpTools::Utils::PathParser::GetFileType(p_previousName) == WpTools::Utils::PathParser::EFileType::MODEL)
		{
			MoveAllEmbeddedResourcesForRenamedModel(p_previousName, p_newName);
		}
	}
	else
	{
		if (auto texture = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::TextureManager>().GetResource(p_previousName, false))
		{
			for (auto [name, instance] : WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::MaterialManager>().GetResources())
			{
				if (instance)
				{
					for (auto& [name, prop] : instance->GetProperties())
					{
						if (const auto pval = std::get_if<WpRendering::Resources::Texture*>(&prop.value); pval && *pval)
						{
							if (*pval == texture)
							{
								prop.value = static_cast<WpRendering::Resources::Texture*>(nullptr);
							}
						}
					}
				}
			}

			auto& assetView = EDITOR_PANEL(Panels::AssetView, "Asset View");
			auto assetViewRes = assetView.GetResource();
			if (auto pval = std::get_if<WpRendering::Resources::Texture*>(&assetViewRes); pval && *pval)
				assetView.ClearResource();

			WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::TextureManager>().UnloadResource(p_previousName);
		}
		
		if (auto shader = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ShaderManager>().GetResource(p_previousName, false))
		{
			auto& materialEditor = EDITOR_PANEL(Panels::MaterialEditor, "Material Editor");

			for (auto[name, instance] : WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::MaterialManager>().GetResources())
				if (instance && instance->GetShader() == shader)
					instance->SetShader(nullptr);

			WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ShaderManager>().UnloadResource(p_previousName);
		}

		if (auto model = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ModelManager>().GetResource(p_previousName, false))
		{
			auto& assetView = EDITOR_PANEL(Panels::AssetView, "Asset View");
			auto assetViewRes = assetView.GetResource();
			if (auto pval = std::get_if<WpRendering::Resources::Model*>(&assetViewRes); pval && *pval)
				assetView.ClearResource();

			if (auto currentScene = m_context.sceneManager.GetCurrentScene())
				for (auto actor : currentScene->GetActors())
					if (auto modelRenderer = actor->GetComponent<WpCore::ECS::Components::CModelRenderer>(); modelRenderer && modelRenderer->GetModel() == model)
						modelRenderer->SetModel(nullptr);

			WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ModelManager>().UnloadResource(p_previousName);
		}

		if (auto material = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::MaterialManager>().GetResource(p_previousName, false))
		{
			auto& materialEditor = EDITOR_PANEL(Panels::MaterialEditor, "Material Editor");
			
			if (materialEditor.GetTarget() == material)
				materialEditor.RemoveTarget();

			auto& assetView = EDITOR_PANEL(Panels::AssetView, "Asset View");
			auto assetViewRes = assetView.GetResource();
			if (auto pval = std::get_if<WpCore::Resources::Material*>(&assetViewRes); pval && *pval)
				assetView.ClearResource();

			if (auto currentScene = m_context.sceneManager.GetCurrentScene())
				for (auto actor : currentScene->GetActors())
					if (auto materialRenderer = actor->GetComponent<WpCore::ECS::Components::CMaterialRenderer>(); materialRenderer)
						materialRenderer->RemoveMaterialByInstance(*material);

			WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::MaterialManager>().UnloadResource(p_previousName);
		}

		if (auto sound = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::SoundManager>().GetResource(p_previousName, false))
		{
			if (auto currentScene = m_context.sceneManager.GetCurrentScene())
				for (auto actor : currentScene->GetActors())
					if (auto audioSource = actor->GetComponent<WpCore::ECS::Components::CAudioSource>(); audioSource && audioSource->GetSound() == sound)
						audioSource->SetSound(nullptr);

			WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::SoundManager>().UnloadResource(p_previousName);
		}
	}

	switch (WpTools::Utils::PathParser::GetFileType(p_previousName))
	{
	case WpTools::Utils::PathParser::EFileType::SCRIPT:
	{
		// Normalize to forward slashes (Behaviour::name uses forward slashes as path separator)
		std::string prev = p_previousName;
		std::string next = p_newName;
		std::replace(prev.begin(), prev.end(), '\\', '/');
		if (next != "?") std::replace(next.begin(), next.end(), '\\', '/');

		if (auto currentScene = m_context.sceneManager.GetCurrentScene())
		{
			for (auto actor : currentScene->GetActors())
			{
				if (next != "?")
					actor->RenameBehaviour(prev, next);
				else
					actor->RemoveBehaviour(prev);
			}
		}

		if (next != "?")
		{
			PropagateFileRenameThroughSavedFilesOfType(prev, next, WpTools::Utils::PathParser::EFileType::SCENE);
			PropagateFileRenameThroughSavedFilesOfType(prev, next, WpTools::Utils::PathParser::EFileType::PREFAB);
		}

		EDITOR_PANEL(Panels::Inspector, "Inspector").Refresh();
		break;
	}
	case WpTools::Utils::PathParser::EFileType::MATERIAL:
		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::SCENE);
		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::PREFAB);
		break;
	case WpTools::Utils::PathParser::EFileType::MODEL:
		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::SCENE);
		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::PREFAB);
		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::MATERIAL);
		break;
	case WpTools::Utils::PathParser::EFileType::SHADER:
		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::MATERIAL);
		break;
	case WpTools::Utils::PathParser::EFileType::TEXTURE:
		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::MATERIAL);
		break;
	case WpTools::Utils::PathParser::EFileType::SOUND:
		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::SCENE);
		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::PREFAB);
		break;
	case WpTools::Utils::PathParser::EFileType::PREFAB:
		if (auto currentScene = m_context.sceneManager.GetCurrentScene())
		{
			for (auto actor : currentScene->GetActors())
			{
				if (actor->GetPrefabSource() == p_previousName)
				{
					actor->SetPrefabSource(p_newName);
				}
			}
		}

		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::SCENE);
		PropagateFileRenameThroughSavedFilesOfType(p_previousName, p_newName, WpTools::Utils::PathParser::EFileType::PREFAB);
		break;
	default:
		break;
	}

	EDITOR_PANEL(Panels::Inspector, "Inspector").Refresh();
	EDITOR_PANEL(Panels::MaterialEditor, "Material Editor").Refresh();
}

uint64_t ReplaceStringInFile(const std::filesystem::path& p_filePath,
	const std::string_view p_searchStr,
	const std::string_view p_replaceStr
)
{
	uint64_t occurences = 0;

	if (!std::filesystem::exists(p_filePath))
	{
		throw std::runtime_error("File does not exist: " + p_filePath.string());
	}

	std::string content;

	if (auto inFile = std::ifstream{ p_filePath, std::ios::in })
	{
		std::stringstream buffer;
		buffer << inFile.rdbuf();
		content = buffer.str();
	}
	else
	{
		throw std::runtime_error("Cannot open file for reading: " + p_filePath.string());
	}
	 
	size_t pos = 0;

	while ((pos = content.find(p_searchStr, pos)) != std::string::npos)
	{
		content.replace(pos, p_searchStr.length(), p_replaceStr);
		pos += p_replaceStr.length();
		++occurences;
	}

	if (occurences > 0)
	{
		if (auto outFile = std::ofstream{ p_filePath, std::ios::out | std::ios::trunc })
		{
			outFile << content;
		}
		else
		{
			throw std::runtime_error("Cannot open file for writing: " + p_filePath.string());
		}
	}

	return occurences;
}

void WpEditor::Core::EditorActions::PropagateFileRenameThroughSavedFilesOfType(
	const std::string& p_previousName,
	const std::string& p_newName,
	WpTools::Utils::PathParser::EFileType p_fileType
)
{
	const bool renameEmbeddedAssets =
		p_newName != "?" &&
		WpTools::Utils::PathParser::GetFileType(p_previousName) == WpTools::Utils::PathParser::EFileType::MODEL;

	const auto replaceFrom = std::string{ ">" + p_previousName + "<" };
	const auto replaceTo = std::string{ ">" + p_newName + "<" };
	const auto embeddedReplaceFrom = std::string{ ">" + p_previousName + ":" };
	const auto embeddedReplaceTo = std::string{ ">" + p_newName + ":" };

	for (const auto& entry : std::filesystem::recursive_directory_iterator(m_context.projectAssetsPath))
	{
		const std::filesystem::path entryPath = entry.path();

		if (WpTools::Utils::PathParser::GetFileType(entryPath.string()) == p_fileType)
		{
			try
			{
				uint64_t occurences = ReplaceStringInFile(entryPath, replaceFrom, replaceTo);

				if (renameEmbeddedAssets)
				{
					occurences += ReplaceStringInFile(entryPath, embeddedReplaceFrom, embeddedReplaceTo);
				}

				if (occurences > 0)
				{
					WPLOG_INFO("Asset retargeting: \"" + p_previousName + "\" to \"" + p_newName + "\" in \"" + entryPath.string() + "\"");
				}
			}
			catch (const std::exception& e)
			{
				const auto errorMessage = std::string{ e.what() };
				WPLOG_ERROR("Asset retargeting failed: " + errorMessage);
			}
		}
	}
}
