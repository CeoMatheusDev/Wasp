/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <tracy/Tracy.hpp>

#include <WpCore/SceneSystem/PrefabOperations.h>
#include <WpDebug/Logger.h>
#include <WpGame/Core/Game.h>
#include <WpTools/Utils/PathParser.h>
#include <WpUI/Widgets/Texts/Text.h>

#ifdef _DEBUG
#include <WpRendering/Features/FrameInfoRenderFeature.h>
#endif

WpGame::Core::Game::Game(Context & p_context) :
	m_context(p_context),
	m_sceneRenderer(*p_context.driver),
	m_fpsCounter(*p_context.window)
	#ifdef _DEBUG
	,
	m_driverInfo(*m_context.driver, *m_context.window),
	m_frameInfo(*m_context.window)
	#endif
{
	m_context.uiManager->SetCanvas(m_canvas);
	m_canvas.AddPanel(m_fpsCounter);
	#ifdef _DEBUG
	m_canvas.AddPanel(m_driverInfo);
	m_canvas.AddPanel(m_frameInfo);
	m_sceneRenderer.AddFeature<
		WpRendering::Features::FrameInfoRenderFeature,
		WpRendering::Features::EFeatureExecutionPolicy::ALWAYS
	>();
	#endif

	/* Prefabs are resolved through the packaged asset roots (Data/User/Assets and Data/Engine) */
	{
		const auto engineAssets = m_context.engineAssetsPath;
		const auto projectAssets = m_context.projectAssetsPath;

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

	std::string startupScenePath = m_context.projectSettings.Get<std::string>("start_scene");
	startupScenePath = WpTools::Utils::PathParser::MakeNonWindowsStyle(startupScenePath);
	m_context.sceneManager.LoadScene(startupScenePath);
	if (auto* currentScene = m_context.sceneManager.GetCurrentScene())
	{
		currentScene->Play();
	}
}

WpGame::Core::Game::~Game()
{
	m_context.sceneManager.UnloadCurrentScene();
}

void WpGame::Core::Game::PreUpdate()
{
	ZoneScoped;

	m_context.device->PollEvents();
}

void RenderCurrentScene(
	WpCore::Rendering::SceneRenderer& p_renderer,
	const WpGame::Core::Context& p_context
)
{
	ZoneScoped;

	if (auto currentScene = p_context.sceneManager.GetCurrentScene())
	{
		if (auto camera = currentScene->FindMainCamera())
		{
			auto [windowWidth, windowHeight] = p_context.window->GetSize();

			p_renderer.AddDescriptor<WpCore::Rendering::SceneRenderer::SceneDescriptor>({
				*currentScene,
			});

			WpRendering::Data::FrameDescriptor frameDescriptor;
			frameDescriptor.renderWidth = windowWidth;
			frameDescriptor.renderHeight = windowHeight;
			frameDescriptor.camera = camera->GetCamera();
			frameDescriptor.outputBuffer = *p_context.framebuffer;

			p_renderer.BeginFrame(frameDescriptor);
			p_renderer.DrawFrame();
			p_renderer.EndFrame();
			return;
		}
	}

	/* Without a scene camera there is no scene pass to clear the output.
	 * Clear the framebuffer explicitly, then let Update blit it to the
	 * swapchain so the window is still presented instead of keeping stale
	 * or undefined contents. */
	p_context.framebuffer->Bind();
	p_renderer.Clear(true, true, true);
	p_context.driver->EnsureRenderPassStarted();
	p_context.framebuffer->Unbind();
}

void WpGame::Core::Game::Update(float p_deltaTime)
{
	if (auto currentScene = m_context.sceneManager.GetCurrentScene())
	{
		{
			#ifdef _DEBUG
			ZoneScopedN("Physics Update");
			#endif

			const auto simulationStepCount = m_context.physicsEngine->Update(p_deltaTime);
			const float fixedDeltaTime = m_context.physicsEngine->GetFixedTimeStep();

			/* The physics simulated as many fixed steps as the frame time required, so must the
			 * fixed update: every call is given the fixed time step instead of the frame time */
			for (auto remainingSteps = simulationStepCount; remainingSteps > 0; --remainingSteps)
				currentScene->FixedUpdate(fixedDeltaTime);
		}

		{
			#ifdef _DEBUG
			ZoneScopedN("Scene Update");
			#endif
			currentScene->Update(p_deltaTime);
			currentScene->LateUpdate(p_deltaTime);
		}

		{
			#ifdef _DEBUG
			ZoneScopedN("Audio Update");
			#endif
			m_context.audioEngine->Update();
		}

	}

	RenderCurrentScene(m_sceneRenderer, m_context);
	m_context.framebuffer->BlitToBackBuffer();
	m_context.sceneManager.Update();

	if  (m_context.inputManager->IsKeyPressed(WpWindowing::Inputs::EKey::KEY_F12))
		m_showDebugInformation = !m_showDebugInformation;

	if (m_showDebugInformation)
	{
		m_fpsCounter.Update(p_deltaTime);
		#ifdef _DEBUG
		auto& frameInfoRenderFeature = m_sceneRenderer.GetFeature<WpRendering::Features::FrameInfoRenderFeature>();
		auto& frameInfo = frameInfoRenderFeature.GetFrameInfo();
		m_frameInfo.Update(frameInfo);
        m_driverInfo.Update();
		#endif
		m_context.uiManager->Render();
	}
}

void WpGame::Core::Game::PostUpdate()
{
	ZoneScoped;

	m_context.window->SwapBuffers();
	m_context.inputManager->ClearEvents();
	m_context.driver->OnFrameCompleted();
}