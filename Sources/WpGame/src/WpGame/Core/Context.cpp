/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <filesystem>

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Rendering/FramebufferUtil.h>
#include <WpCore/Scripting/ScriptEngine.h>

#include <WpDebug/Logger.h>

#include <WpGame/Core/Context.h>
#include <WpTools/Utils/PathParser.h>
#include <WpTools/Utils/SystemCalls.h>

using namespace WpCore::Global;
using namespace WpCore::ResourceManagement;

std::array<int, 4> CalculateOptimalWindowSizeAndPosition(
	const std::array<int, 4>& p_workAreaSize,
	std::array<int, 2> p_resolution
)
{
	const auto [workAreaX, workAreaY, workAreaWidth, workAreaHeight] = p_workAreaSize;

	std::array<int, 2> finalResolution = p_resolution;

	// Check if the given resolution fits in the workArea. If not, keep reducing it until it fits
	while (finalResolution[0] > workAreaWidth || finalResolution[1] > workAreaHeight)
	{
		finalResolution[0] /= 2;
		finalResolution[1] /= 2;
	}

	if (finalResolution != p_resolution)
	{
		WPLOG_WARNING("The target resolution didn't fit in the work area. It has been reduced to " + std::to_string(finalResolution[0]) + "x" + std::to_string(finalResolution[1]));
	}

	return {
		workAreaX + workAreaWidth / 2 - finalResolution[0] / 2,
		workAreaY + workAreaHeight / 2 - finalResolution[1] / 2,
		finalResolution[0],
		finalResolution[1]
	};
}

WpGame::Core::Context::Context() :
	engineAssetsPath(std::filesystem::current_path() / "Data" / "Engine"),
	projectAssetsPath(std::filesystem::current_path() / "Data" / "User" / "Assets"),
	projectSettings((std::filesystem::current_path() / "Data" / "User" / "Game.ini").string()),
	sceneManager(projectAssetsPath.string(), engineAssetsPath.string())
{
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
	projectSettings.TryGet("samples", deviceSettings.samples);

	WpWindowing::Settings::WindowSettings windowSettings;
	projectSettings.TryGet("executable_name", windowSettings.title);
	std::array<int, 2> targetWindowResolution = { 1280, 720 };
	projectSettings.TryGet("x_resolution", targetWindowResolution[0]);
	projectSettings.TryGet("y_resolution", targetWindowResolution[1]);
	windowSettings.maximized = false;
	projectSettings.TryGet("resizable", windowSettings.resizable);
	projectSettings.TryGet("fullscreen", windowSettings.fullscreen);
	projectSettings.TryGet("samples", windowSettings.samples);

	/* Window creation */
	device = std::make_unique<WpWindowing::Context::Device>(deviceSettings);
	if (windowSettings.fullscreen)
	{
		windowSettings.width = targetWindowResolution[0];
		windowSettings.height = targetWindowResolution[1];
	}
	else
	{
		const auto workAreaSize = device->GetWorkAreaSize();
		const auto bestFitWindowSizeAndPosition = CalculateOptimalWindowSizeAndPosition(workAreaSize, targetWindowResolution);
		windowSettings.x = bestFitWindowSizeAndPosition[0];
		windowSettings.y = bestFitWindowSizeAndPosition[1];
		windowSettings.width = bestFitWindowSizeAndPosition[2];
		windowSettings.height = bestFitWindowSizeAndPosition[3];
	}
	window = std::make_unique<WpWindowing::Window>(*device, windowSettings);
	bool useFallbackWindowIcon = true;
	if (const std::string windowIconPath = projectSettings.GetOrDefault("window_icon", std::string{}); !windowIconPath.empty())
	{
		const std::filesystem::path realPath = WpTools::Utils::PathParser::GetRealPath(
			std::filesystem::path{ windowIconPath },
			engineAssetsPath,
			projectAssetsPath
		);

		useFallbackWindowIcon = !std::filesystem::exists(realPath) || !window->SetIcon(realPath.string());
	}
	if (useFallbackWindowIcon)
	{
		const auto fallbackWindowIconPath = engineAssetsPath / "Textures" / "WaspEngine.png";
		if (!window->SetIcon(fallbackWindowIconPath.string()))
		{
			WPLOG_WARNING("Fallback window icon could not be loaded from: " + fallbackWindowIconPath.string());
		}
	}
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

	device->SetVsync(projectSettings.GetOrDefault<bool>("vsync", true));

	WpRendering::Data::PipelineState basePSO;
	basePSO.multisample = projectSettings.GetOrDefault<bool>("multisampling", false);

	/* Graphics context creation */
	WpRendering::Settings::DriverSettings driverSettings;
#ifdef _DEBUG
	driverSettings.debugMode = true;
#else
	driverSettings.debugMode = false;
#endif
	driverSettings.defaultPipelineState = basePSO;
	driverSettings.window = window.get();
	/* Machine-local state (the blob is driver/GPU specific), kept out of the
	 * packaged data folder so a read-only install still works */
	driverSettings.pipelineCachePath = (
		std::filesystem::path{ WpTools::Utils::SystemCalls::GetPathToAppdata() } /
		"WaspEngine" / "WaspGame" / "Cache" / "pipeline_cache.bin"
	).string();
	driver = std::make_unique<WpRendering::Context::Driver>(driverSettings);

	uiManager = std::make_unique<WpUI::Core::UIManager>(
		*window,
		WpUI::Styling::EStyle::DEFAULT_DARK
	);

	const auto fontPath = engineAssetsPath / "Fonts" / "Roboto-Regular.ttf";

	uiManager->LoadFont("Roboto", fontPath, 15.0f);
	uiManager->UseFont("Roboto");
	uiManager->EnableEditorLayoutSave(false);
	uiManager->EnableDocking(false);

	/* Audio */
	audioEngine = std::make_unique<WpAudio::Core::AudioEngine>();

	/* Physics engine */
	const int physicsFrequency = projectSettings.GetOrDefault<int>("physics_frequency", 60);

	physicsEngine = std::make_unique<WpPhysics::Core::PhysicsEngine>(WpPhysics::Settings::PhysicsSettings{
		{ 0.0f, projectSettings.Get<float>("gravity"), 0.0f },
		WpPhysics::Settings::CollisionMatrix::FromString(
			projectSettings.GetOrDefault<std::string>("collision_matrix", WpPhysics::Settings::CollisionMatrix{}.ToString())
		),
		1.0f / static_cast<float>(physicsFrequency > 0 ? physicsFrequency : 60)
	});

	/* Scripting */
	scriptEngine = std::make_unique<WpCore::Scripting::ScriptEngine>(
		projectAssetsPath,
		engineAssetsPath
	);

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

	framebuffer = std::make_unique<WpRendering::Graphics::Framebuffer>("Main");

	/* The scene target is linear and HDR: lighting accumulates unbounded values,
	 * the bloom and the tone mapping read them, and the gamma curve is applied
	 * once at the end of the post-process stack. An 8-bit sRGB attachment here
	 * would clamp everything to 1.0 before tone mapping and quantize the whole
	 * chain to 8 bits (see the colour pipeline notes in Docs/Rendering.md). */
WpCore::Rendering::FramebufferUtil::SetupFramebuffer(
		*framebuffer,
		windowSettings.width,
		windowSettings.height,
		true, false, false, false
	);

	window->FramebufferResizeEvent.AddListener([this](unsigned short width, unsigned short height) {
		framebuffer->Resize(width, height);
	});
}

WpGame::Core::Context::~Context()
{
	modelManager.UnloadResources();
	textureManager.UnloadResources();
	shaderManager.UnloadResources();
	materialManager.UnloadResources();
	soundManager.UnloadResources();
}
