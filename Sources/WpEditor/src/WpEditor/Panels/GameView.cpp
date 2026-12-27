/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpRendering/Features/FrameInfoRenderFeature.h>

#include <WpCore/ECS/Components/CCamera.h>
#include <WpCore/Helpers/InputHelpers.h>
#include <WpCore/Rendering/SceneRenderer.h>

#include "WpEditor/Panels/GameView.h"
#include "WpEditor/Core/EditorActions.h"
#include "WpEditor/Settings/EditorSettings.h"

WpEditor::Panels::GameView::GameView
(
	const std::string & p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings & p_windowSettings
) :
	AView(p_title, p_opened, p_windowSettings),
	m_sceneManager(EDITOR_CONTEXT(sceneManager))
{
	m_renderer = std::make_unique<WpCore::Rendering::SceneRenderer>(*EDITOR_CONTEXT(driver));
	m_renderer->AddFeature<
		WpRendering::Features::FrameInfoRenderFeature,
		WpRendering::Features::EFeatureExecutionPolicy::ALWAYS
	>();

	WpCore::Helpers::InputHelpers::SetMousePositionProvider([this]() { return GetMousePosition(); });
	WpCore::Helpers::InputHelpers::SetViewportSizeProvider([this]() {
		const auto [width, height] = GetSafeSize();
		return WpMaths::FVector2{ static_cast<float>(width), static_cast<float>(height) };
	});
}

WpRendering::Entities::Camera* WpEditor::Panels::GameView::GetCamera()
{
	if (auto scene = m_sceneManager.GetCurrentScene())
	{
		if (auto camera = scene->FindMainCamera())
		{
			return &camera->GetCamera();
		}
	}

	return nullptr;
}

WpCore::SceneSystem::Scene* WpEditor::Panels::GameView::GetScene()
{
	return m_sceneManager.GetCurrentScene();
}

