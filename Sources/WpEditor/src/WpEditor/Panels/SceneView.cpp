/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Components/CMaterialRenderer.h>

#include <WpEditor/Rendering/DebugSceneRenderer.h>
#include <WpEditor/Rendering/PickingRenderPass.h>
#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Panels/SceneView.h>
#include <WpEditor/Panels/GameView.h>
#include <WpEditor/Settings/EditorSettings.h>

#include <WpUI/Plugins/DDTarget.h>

namespace
{
	WpTools::Utils::OptRef<WpCore::ECS::Actor> GetActorFromPickingResult(
		WpEditor::Rendering::PickingRenderPass::PickingResult p_result
	)
	{
		if (p_result)
		{
			if (const auto actor = std::get_if<WpTools::Utils::OptRef<WpCore::ECS::Actor>>(&p_result.value()))
			{
				return *actor;
			}
		}

		return std::nullopt;
	}
}

WpEditor::Panels::SceneView::SceneView
(
	const std::string& p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings
) : AViewControllable(p_title, p_opened, p_windowSettings),
	m_sceneManager(EDITOR_CONTEXT(sceneManager))
{
	m_renderer = std::make_unique<WpEditor::Rendering::DebugSceneRenderer>(*EDITOR_CONTEXT(driver));

	m_camera.SetFar(5000.0f);

	m_fallbackMaterial.SetShader(EDITOR_CONTEXT(shaderManager)[":Shaders\\Unlit.wpfx"]);
	m_fallbackMaterial.SetProperty("u_Diffuse", WpMaths::FVector4{ 1.f, 0.f, 1.f, 1.0f });
	m_fallbackMaterial.SetProperty("u_DiffuseMap", static_cast<WpRendering::Resources::Texture*>(nullptr));

	m_image->AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, WpUI::Widgets::Layout::Group*>>>("File").DataReceivedEvent += [this](auto p_data)
	{
		const std::string path = p_data.first;

		using namespace WpTools::Utils;
		using enum PathParser::EFileType;

		switch (PathParser::GetFileType(path))
		{
			case SCENE: OnSceneDropped(path); break;
			case MODEL: OnModelDropped(path); break;
			case MATERIAL: OnMaterialDropped(path); break;
			case PREFAB: OnPrefabDropped(path); break;
			default: break;
		}
	};
	
	WpCore::ECS::Actor::DestroyedEvent += [this](const WpCore::ECS::Actor& actor)
	{
		if (m_highlightedActor.has_value() && m_highlightedActor.value().GetID() == actor.GetID())
		{
			m_highlightedActor.reset();
		}
	};
}

void WpEditor::Panels::SceneView::Update(float p_deltaTime)
{
	AViewControllable::Update(p_deltaTime);

	using namespace WpWindowing::Inputs;

	if (IsFocused() && !m_cameraController.IsRightMousePressed())
	{
		if (EDITOR_CONTEXT(inputManager)->IsKeyPressed(EKey::KEY_W))
		{
			SetGizmoOperation(Core::EGizmoOperation::TRANSLATE);
		}

		if (EDITOR_CONTEXT(inputManager)->IsKeyPressed(EKey::KEY_E))
		{
			SetGizmoOperation(Core::EGizmoOperation::ROTATE);
		}

		if (EDITOR_CONTEXT(inputManager)->IsKeyPressed(EKey::KEY_R))
		{
			SetGizmoOperation(Core::EGizmoOperation::SCALE);
		}
	}
}

void WpEditor::Panels::SceneView::InitFrame()
{
	AViewControllable::InitFrame();

	WpTools::Utils::OptRef<WpCore::ECS::Actor> selectedActor;

	if (EDITOR_EXEC(IsAnyActorSelected()))
	{
		selectedActor = EDITOR_EXEC(GetSelectedActor());
	}

	m_renderer->AddDescriptor<Rendering::DebugSceneRenderer::DebugSceneDescriptor>({
		m_currentOperation,
		m_highlightedActor,
		selectedActor,
		m_highlightedGizmoDirection
	});

	auto& pickingPass = m_renderer->GetPass<WpEditor::Rendering::PickingRenderPass>("Picking");

	// Enable picking pass only when the scene view is hovered, not picking, and not operating the camera
	pickingPass.SetEnabled(
		IsHovered() &&
		!m_gizmoOperations.IsPicking() &&
		!m_cameraController.IsOperating()
	);
}

WpCore::SceneSystem::Scene* WpEditor::Panels::SceneView::GetScene()
{
	return m_sceneManager.GetCurrentScene();
}

void WpEditor::Panels::SceneView::SetGizmoOperation(WpEditor::Core::EGizmoOperation p_operation)
{
	m_currentOperation = p_operation;
	EDITOR_EVENT(EditorOperationChanged).Invoke(m_currentOperation);
}

WpEditor::Core::EGizmoOperation WpEditor::Panels::SceneView::GetGizmoOperation() const
{
	return m_currentOperation;
}

WpCore::Rendering::SceneRenderer::SceneDescriptor WpEditor::Panels::SceneView::CreateSceneDescriptor()
{
	auto descriptor = AViewControllable::CreateSceneDescriptor();
	descriptor.fallbackMaterial = m_fallbackMaterial;

	if (Settings::EditorSettings::DebugFrustumCulling)
	{
		auto& scene = *GetScene();

		if (auto mainCameraComponent = scene.FindMainCamera())
		{
			auto& sceneCamera = mainCameraComponent->GetCamera();
			m_camera.SetFrustumGeometryCulling(sceneCamera.HasFrustumGeometryCulling());
			m_camera.SetFrustumLightCulling(sceneCamera.HasFrustumLightCulling());
			descriptor.frustumOverride = sceneCamera.GetFrustum();
		}
	}

	return descriptor;
}

void WpEditor::Panels::SceneView::DrawFrame()
{
	WpEditor::Panels::AViewControllable::DrawFrame();
	HandleActorPicking();
}

bool IsResizing()
{
	auto cursor = ImGui::GetMouseCursor();

	return
		cursor == ImGuiMouseCursor_ResizeEW ||
		cursor == ImGuiMouseCursor_ResizeNS ||
		cursor == ImGuiMouseCursor_ResizeNWSE ||
		cursor == ImGuiMouseCursor_ResizeNESW ||
		cursor == ImGuiMouseCursor_ResizeAll;
}

void WpEditor::Panels::SceneView::HandleActorPicking()
{
	using namespace WpWindowing::Inputs;

	auto& inputManager = *EDITOR_CONTEXT(inputManager);

	if (inputManager.IsMouseButtonReleased(EMouseButton::MOUSE_BUTTON_LEFT))
	{
		m_gizmoOperations.StopPicking();
	}

	if (!m_gizmoOperations.IsPicking() && IsHovered() && !IsResizing())
	{
		const auto pickingResult = GetPickingResult();

		m_highlightedActor = {};
		m_highlightedGizmoDirection = {};

		if (!m_cameraController.IsRightMousePressed() && pickingResult.has_value())
		{
			if (const auto pval = std::get_if<WpTools::Utils::OptRef<WpCore::ECS::Actor>>(&pickingResult.value()))
			{
				m_highlightedActor = *pval;
			}
			else if (const auto pval = std::get_if<WpEditor::Core::GizmoBehaviour::EDirection>(&pickingResult.value()))
			{
				m_highlightedGizmoDirection = *pval;
			}
		}
		else
		{
			m_highlightedActor = {};
			m_highlightedGizmoDirection = {};
		}

		if (inputManager.IsMouseButtonPressed(EMouseButton::MOUSE_BUTTON_LEFT) && !m_cameraController.IsRightMousePressed())
		{
			if (m_highlightedGizmoDirection)
			{
				m_gizmoOperations.StartPicking(
					EDITOR_EXEC(GetSelectedActor()),
					m_camera.GetPosition(),
					m_currentOperation,
					m_highlightedGizmoDirection.value());
			}
			else if (m_highlightedActor)
			{
				EDITOR_EXEC(SelectActor(m_highlightedActor.value()));
			}
			else
			{
				EDITOR_EXEC(UnselectActor());
			}
		}
	}
	else
	{
		m_highlightedActor = std::nullopt;
		m_highlightedGizmoDirection = std::nullopt;
	}

	if (m_gizmoOperations.IsPicking())
	{
		auto [winWidth, winHeight] = GetSafeSize();

		m_gizmoOperations.SetCurrentMouse(GetMousePosition());
		m_gizmoOperations.ApplyOperation(m_camera.GetViewMatrix(), m_camera.GetProjectionMatrix(), m_camera.GetPosition(), { static_cast<float>(winWidth), static_cast<float>(winHeight) });
		m_highlightedGizmoDirection = m_gizmoOperations.GetDirection();
	}
}

WpEditor::Rendering::PickingRenderPass::PickingResult WpEditor::Panels::SceneView::GetPickingResult()
{
	const auto mousePosition = GetMousePosition();

	auto& scene = *GetScene();

	auto& actorPickingFeature = m_renderer->GetPass<WpEditor::Rendering::PickingRenderPass>("Picking");

	return actorPickingFeature.ReadbackPickingResult(
		scene,
		static_cast<uint32_t>(mousePosition.x),
		static_cast<uint32_t>(mousePosition.y)
	);
}

void WpEditor::Panels::SceneView::OnSceneDropped(const std::string& p_path)
{
	EDITOR_EXEC(LoadSceneFromDisk(p_path));
}

void WpEditor::Panels::SceneView::OnModelDropped(const std::string& p_path)
{
	EDITOR_EXEC(CreateActorWithModel(p_path, true));
}

void WpEditor::Panels::SceneView::OnMaterialDropped(const std::string& p_path)
{
	const auto pickingResult = GetPickingResult();

	if (auto actor = GetActorFromPickingResult(pickingResult))
	{
		if (auto materialRenderer = actor->GetComponent<WpCore::ECS::Components::CMaterialRenderer>())
		{
			const auto resourcePath = EDITOR_EXEC(GetResourcePath(p_path));

			if (const auto material = EDITOR_CONTEXT(materialManager)[resourcePath])
			{
				materialRenderer->SetMaterialAtIndex(0, *material);
			}
		}
	}
}

void WpEditor::Panels::SceneView::OnPrefabDropped(const std::string& p_path)
{
	if (auto* actor = EDITOR_EXEC(InstantiatePrefab(p_path)); actor)
	{
		EDITOR_EXEC(SelectActor(*actor));
	}
}
