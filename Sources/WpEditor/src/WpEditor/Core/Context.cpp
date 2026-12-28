/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <filesystem>

#include <WpCore/AssetSystem/AssetDatabase.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/SceneSystem/PrefabOperations.h>
#include <WpCore/Scripting/ScriptEngine.h>
#include <WpDebug/Assertion.h>
#include <WpDebug/Logger.h>
#include <WpEditor/Core/Context.h>
#include <WpEditor/Utils/FileSystem.h>
#include <WpEditor/Utils/ProjectManagement.h>
#include <WpEditor/Settings/EditorSettings.h>
#include <WpRendering/Entities/Light.h>
#include <WpTools/Utils/SystemCalls.h>
#include <optional>

using namespace WpCore::Global;
using namespace WpCore::ResourceManagement;

constexpr std::array<std::pair<int, int>, 13> kResolutions
{
	std::make_pair(640, 360), // nHD
	std::make_pair(854, 480), // FWVGA
	std::make_pair(960, 540), // qHD
	std::make_pair(1024, 576), // WSVGA
	std::make_pair(1280, 720), // HD
	std::make_pair(1366, 768), // FWXGA
	std::make_pair(1600, 900), // HD+
	std::make_pair(1920, 1080), // Full HD
	std::make_pair(2560, 1440), // QHD
	std::make_pair(3200, 1800), // QHD+
	std::make_pair(3840, 2160), // 4K UHD
	std::make_pair(5120, 2880), // 5K
	std::make_pair(7680, 4320), // 8K UHD
};

std::array<int, 4> FindBestFitWindowSizeAndPosition(std::array<int, 4> p_workAreaSize)
{
	// Extract work area dimensions
	int workAreaX = p_workAreaSize[0];
	int workAreaY = p_workAreaSize[1];
	int workAreaWidth = p_workAreaSize[2];
	int workAreaHeight = p_workAreaSize[3];

	// Iterate over available resolutions
	for (auto it = kResolutions.rbegin(); it != kResolutions.rend(); ++it)
	{
		int width = it->first;
		int height = it->second;

		// Check if resolution fits within work area
		if (width <= workAreaWidth && height <= workAreaHeight)
		{
			// Center the resolution within the work area
			int posX = workAreaX + workAreaWidth / 2 - width / 2;
			int posY = workAreaY + workAreaHeight / 2 - height / 2;

			return { posX, posY, width, height };
		}
	}

	WPASSERT(false, "No resolution found to fit the work area");
	return {};
}

WpEditor::Core::Context::Context(const std::filesystem::path& p_projectFolder) :
	projectFolder(p_projectFolder),
	projectFile(Utils::ProjectManagement::GetProjectFile(p_projectFolder)),
	engineAssetsPath(std::filesystem::current_path() / "Data" / "Engine"),
	projectAssetsPath(projectFolder / "Assets"),
	editorAssetsPath(std::filesystem::current_path() / "Data" / "Editor"),
	sceneManager(projectAssetsPath.string(), engineAssetsPath.string()),
	projectSettings(projectFile.string())
{
	if (!IsProjectSettingsIntegrityVerified())
	{
		ResetProjectSettings();
		projectSettings.Rewrite();
	}

	ModelManager::ProvideAssetPaths(projectAssetsPath, engineAssetsPath);
	TextureManager::ProvideAssetPaths(projectAssetsPath, engineAssetsPath);
	ShaderManager::ProvideAssetPaths(projectAssetsPath, engineAssetsPath);
	MaterialManager::ProvideAssetPaths(projectAssetsPath, engineAssetsPath);
	SoundManager::ProvideAssetPaths(projectAssetsPath, engineAssetsPath);

	materialManager.ProvideStandardShaderDefinition({
		.shaderPath = ":Shaders/Standard.wpfx"
	});

	/* Settings */
	WpWindowing::Settings::DeviceSettings deviceSettings;

	/* Window creation */
	device = std::make_unique<WpWindowing::Context::Device>(deviceSettings);
	const auto workAreaSize = device->GetWorkAreaSize();
	const auto bestFitWindowSizeAndPosition = FindBestFitWindowSizeAndPosition(workAreaSize);
	windowSettings.title = "Wasp";
	windowSettings.x = bestFitWindowSizeAndPosition[0];
	windowSettings.y = bestFitWindowSizeAndPosition[1];
	windowSettings.width = bestFitWindowSizeAndPosition[2];
	windowSettings.height = bestFitWindowSizeAndPosition[3];
	window = std::make_unique<WpWindowing::Window>(*device, windowSettings);
	const auto fallbackWindowIconPath = engineAssetsPath / "Textures" / "WaspEngine.png";
	window->SetIcon(fallbackWindowIconPath.string());
	inputManager = std::make_unique<WpWindowing::Inputs::InputManager>(*window);
	inputActionMap = std::make_unique<WpWindowing::Inputs::InputActionMap>(*inputManager);

	/* Controls can be declared in Data/User/Input.ini (see InputMapFormat for
	 * the format). The file is optional: without it the game runs with the
	 * actions the code/scripts bind, and a bad line only costs that line */
	const auto inputMapPath = std::filesystem::current_path() / "Data" / "User" / "Input.ini";
	if (std::filesystem::exists(inputMapPath))
	{
		const auto inputMapReport = inputActionMap->LoadFromFile(inputMapPath.string());

		for (const auto& issue : inputMapReport.issues)
			WPLOG_WARNING("Input map " + inputMapPath.string() + ": " + issue);

		if (inputMapReport.success)
			WPLOG_INFO(
				"Input map loaded from " + inputMapPath.string() + " (" + std::to_string(inputMapReport.actions)
				+ " action(s), " + std::to_string(inputMapReport.bindings) + " binding(s))"
			);
		else
			WPLOG_ERROR("Input map " + inputMapPath.string() + " was ignored (see the warnings above)");
	}
	window->MakeCurrentContext();
	device->SetVsync(true);

	/* Graphics context creation */
	WpRendering::Settings::DriverSettings driverSettings;
	driverSettings.debugMode = true;
	driverSettings.window = window.get();
	/* Pipelines compiled at runtime are cached on disk, so the next startup
	 * does not pay for them again (the blob is validated by the driver) */
	driverSettings.pipelineCachePath = WpEditor::Utils::FileSystem::kPipelineCacheFilePath.string();
	driver = std::make_unique<WpRendering::Context::Driver>(driverSettings);

	std::filesystem::create_directories(Utils::FileSystem::kEditorDataPath);

	uiManager = std::make_unique<WpUI::Core::UIManager>(
		*window,
		static_cast<WpUI::Styling::EStyle>(WpEditor::Settings::EditorSettings::ColorTheme.Get())
	);

	if (!std::filesystem::exists(WpEditor::Utils::FileSystem::kLayoutFilePath))
	{
		const auto defaultLayoutPath = std::filesystem::current_path() / "Config" / "layout.ini";
		uiManager->ResetLayout(defaultLayoutPath.string());
	}

	const auto fontPath = editorAssetsPath / "Fonts" / "Roboto-Regular.ttf";
	uiManager->LoadFont("Roboto", fontPath, 15.0f);
	uiManager->UseFont("Roboto");
	const int uiScale = Settings::EditorSettings::UIScale.Get();
	uiManager->SetScale(uiScale == 0 ? std::nullopt : std::make_optional(uiScale / 100.0f));
	uiManager->SetEditorLayoutSaveFilename(WpEditor::Utils::FileSystem::kLayoutFilePath.string());
	uiManager->SetEditorLayoutAutosaveFrequency(60.0f);
	uiManager->EnableEditorLayoutSave(true);
	uiManager->EnableDocking(true);

	/* Audio */
	audioEngine = std::make_unique<WpAudio::Core::AudioEngine>();

	/* Editor resources */
	editorResources = std::make_unique<WpEditor::Core::EditorResources>(editorAssetsPath.string());

	/* Physics engine */
	physicsEngine = std::make_unique<WpPhysics::Core::PhysicsEngine>(WpPhysics::Settings::PhysicsSettings{ {0.0f, -9.81f, 0.0f } });

	/* Scripting */
	scriptEngine = std::make_unique<WpCore::Scripting::ScriptEngine>(
		projectAssetsPath,
		engineAssetsPath
	);

	// Ensures lua project files are up-to-date. This is necessary for Lua's LSP to function properly.
	// If WaspEngine's installation directory changes, references to engine symbols would be lost,
	// hence this invocation.
	scriptEngine->CreateProjectFiles(
		projectFolder,
		Settings::EditorSettings::RegenerateScriptingProjectFilesOnStartup
	);

	/* Asset database: gives every asset a stable GUID and tracks dependencies */
	assetDatabase = std::make_unique<WpCore::AssetSystem::AssetDatabase>(projectAssetsPath, engineAssetsPath);
	assetDatabase->Refresh();

	/* Prefabs resolve their source files through the asset roots */
	{
		const auto engineAssets = engineAssetsPath;
		const auto projectAssets = projectAssetsPath;

		WpCore::SceneSystem::PrefabOperations::SetAssetPathResolver(
			[engineAssets, projectAssets](const std::string& p_path) -> std::filesystem::path
			{
				if (p_path.empty())
				{
					return {};
				}

				if (p_path.front() == ':')
				{
					return engineAssets / p_path.substr(1);
				}

				const std::filesystem::path path{ p_path };

				if (path.is_absolute())
				{
					return path;
				}

				return projectAssets / path;
			}
		);
	}

	/* Service Locator providing */
	ServiceLocator::Provide<WpPhysics::Core::PhysicsEngine>(*physicsEngine);
	ServiceLocator::Provide<ModelManager>(modelManager);
	ServiceLocator::Provide<TextureManager>(textureManager);
	ServiceLocator::Provide<ShaderManager>(shaderManager);
	ServiceLocator::Provide<MaterialManager>(materialManager);
	ServiceLocator::Provide<SoundManager>(soundManager);
	ServiceLocator::Provide<WpWindowing::Inputs::InputManager>(*inputManager);
	ServiceLocator::Provide<WpWindowing::Inputs::InputActionMap>(*inputActionMap);
	ServiceLocator::Provide<WpWindowing::Window>(*window);
	ServiceLocator::Provide<WpCore::SceneSystem::SceneManager>(sceneManager);
	ServiceLocator::Provide<WpAudio::Core::AudioEngine>(*audioEngine);
	ServiceLocator::Provide<WpCore::Scripting::ScriptEngine>(*scriptEngine);

	ApplyProjectSettings();
}

WpEditor::Core::Context::~Context()
{
	modelManager.UnloadResources();
	textureManager.UnloadResources();
	shaderManager.UnloadResources();
	materialManager.UnloadResources();
	soundManager.UnloadResources();
}

void WpEditor::Core::Context::ResetProjectSettings()
{
	projectSettings.RemoveAll();
	projectSettings.Add<float>("gravity", -9.81f);
	projectSettings.Add<int>("physics_frequency", 60);
	projectSettings.Add<int>("x_resolution", 1280);
	projectSettings.Add<int>("y_resolution", 720);
	projectSettings.Add<bool>("fullscreen", false);
	projectSettings.Add<bool>("resizable", false);
	projectSettings.Add<std::string>("executable_name", "Game");
	projectSettings.Add<std::string>("start_scene", "");
	projectSettings.Add<bool>("vsync", true);
	projectSettings.Add<bool>("multisampling", false);
	projectSettings.Add<int>("samples", 4);
	projectSettings.Add<int>("build_type", 0);
	projectSettings.Add<std::string>("window_icon", "");
	projectSettings.Add<std::string>("collision_matrix", WpPhysics::Settings::CollisionMatrix{}.ToString());
}

bool WpEditor::Core::Context::IsProjectSettingsIntegrityVerified()
{
	return
		projectSettings.IsKeyExisting("gravity") &&
		projectSettings.IsKeyExisting("physics_frequency") &&
		projectSettings.IsKeyExisting("x_resolution") &&
		projectSettings.IsKeyExisting("y_resolution") &&
		projectSettings.IsKeyExisting("fullscreen") &&
		projectSettings.IsKeyExisting("resizable") &&
		projectSettings.IsKeyExisting("executable_name") &&
		projectSettings.IsKeyExisting("start_scene") &&
		projectSettings.IsKeyExisting("vsync") &&
		projectSettings.IsKeyExisting("multisampling") &&
		projectSettings.IsKeyExisting("samples") &&
		projectSettings.IsKeyExisting("build_type") &&
		projectSettings.IsKeyExisting("window_icon") &&
		projectSettings.IsKeyExisting("collision_matrix");
}

void WpEditor::Core::Context::ApplyProjectSettings()
{
	physicsEngine->SetGravity({ 0.0f, projectSettings.Get<float>("gravity"), 0.0f });

	const int physicsFrequency = projectSettings.GetOrDefault<int>("physics_frequency", 60);
	physicsEngine->SetFixedTimeStep(1.0f / static_cast<float>(physicsFrequency > 0 ? physicsFrequency : 60));

	physicsEngine->SetCollisionMatrix(WpPhysics::Settings::CollisionMatrix::FromString(
		projectSettings.GetOrDefault<std::string>("collision_matrix", WpPhysics::Settings::CollisionMatrix{}.ToString())
	));
}
