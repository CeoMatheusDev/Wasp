/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpEditor/Panels/AViewControllable.h"
#include "WpEditor/Rendering/DebugSceneRenderer.h"
#include "WpEditor/Rendering/GridRenderPass.h"
#include "WpEditor/Core/EditorActions.h"
#include "WpEditor/Settings/EditorSettings.h"

const WpMaths::FVector3 kDefaultGridColor{ 1.0f, 1.0f, 1.0f };
const WpMaths::FVector3 kDefaultClearColor{ 0.0f, 0.0f, 0.0f };
const WpMaths::FVector3 kDefaultCameraPosition{ -10.0f, 3.0f, 10.0f };
const WpMaths::FQuaternion kDefaultCameraRotation({ 0.0f, 135.0f, 0.0f });

WpEditor::Panels::AViewControllable::AViewControllable(
	const std::string& p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings
) :
	AView(p_title, p_opened, p_windowSettings),
	m_cameraController(*this, m_camera)
{
	ResetCameraTransform();
	ResetGridColor();
	ResetClearColor();
}

void WpEditor::Panels::AViewControllable::Update(float p_deltaTime)
{
	m_cameraController.HandleInputs(p_deltaTime);
	AView::Update(p_deltaTime);
}

void WpEditor::Panels::AViewControllable::InitFrame()
{
	m_camera.SetFrustumGeometryCulling(Settings::EditorSettings::EditorFrustumGeometryCulling);
	m_camera.SetFrustumLightCulling(Settings::EditorSettings::EditorFrustumLightCulling);

	AView::InitFrame();

	m_renderer->AddDescriptor<Rendering::GridRenderPass::GridDescriptor>({
		m_gridColor,
		m_camera.GetPosition()
	});
}

void WpEditor::Panels::AViewControllable::ResetCameraTransform()
{
	m_camera.transform->SetWorldPosition(kDefaultCameraPosition);
	m_camera.transform->SetWorldRotation(kDefaultCameraRotation);
}

WpEditor::Core::CameraController& WpEditor::Panels::AViewControllable::GetCameraController()
{
	return m_cameraController;
}

WpRendering::Entities::Camera* WpEditor::Panels::AViewControllable::GetCamera()
{
	return &m_camera;
}

const WpMaths::FVector3& WpEditor::Panels::AViewControllable::GetGridColor() const
{
	return m_gridColor;
}

void WpEditor::Panels::AViewControllable::SetGridColor(const WpMaths::FVector3& p_color)
{
	m_gridColor = p_color;
}

void WpEditor::Panels::AViewControllable::ResetGridColor()
{
	m_gridColor = kDefaultGridColor;
}

void WpEditor::Panels::AViewControllable::ResetClearColor()
{
	m_camera.SetClearColor(kDefaultClearColor);
}
