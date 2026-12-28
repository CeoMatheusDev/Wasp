/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <tracy/Tracy.hpp>

#include <WpCore/Rendering/FramebufferUtil.h>
#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Panels/AView.h>
#include <WpEditor/Settings/EditorSettings.h>
#include <WpRendering/Utils/Profiling.h>

WpEditor::Panels::AView::AView
(
	const std::string& p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings
) : PanelWindow(p_title, p_opened, p_windowSettings),
	m_framebuffer(p_title)
{
	/* Same target layout as the game (linear HDR + depth/stencil): the panel
	 * shows the result of the same render chain, and ImGui draws the texture
	 * into the backbuffer, where the gamma curve is applied */
WpCore::Rendering::FramebufferUtil::SetupFramebuffer(
		m_framebuffer,
		static_cast<uint32_t>(GetSize().x),
		static_cast<uint32_t>(GetSize().y),
		true, true, false, false
	);

	const auto tex = m_framebuffer.GetAttachment<WpRendering::Graphics::Texture>(WpRendering::Types::EFramebufferAttachment::COLOR);
	m_image = &CreateWidget<WpUI::Widgets::Visual::Image>(tex->GetID(), WpMaths::FVector2{0.f, 0.f});
	scrollable = false;
}

void WpEditor::Panels::AView::Update(float p_deltaTime)
{
}

void WpEditor::Panels::AView::_Draw_Impl()
{
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	WpUI::Panels::PanelWindow::_Draw_Impl();
	ImGui::PopStyleVar();
}

void WpEditor::Panels::AView::InitFrame()
{
	m_renderer->AddDescriptor<WpCore::Rendering::SceneRenderer::SceneDescriptor>(
		CreateSceneDescriptor()
	);
}

void WpEditor::Panels::AView::Render()
{
	auto [winWidth, winHeight] = GetSafeSize();
	m_image->size = WpMaths::FVector2(static_cast<float>(winWidth), static_cast<float>(winHeight));

	auto camera = GetCamera();
	auto scene = GetScene();

	if (winWidth > 0 && winHeight > 0 && camera && scene)
	{
		FrameMarkStart(name.c_str());

		m_framebuffer.Resize(winWidth, winHeight);

		InitFrame();

		WpRendering::Data::FrameDescriptor frameDescriptor;
		frameDescriptor.renderWidth = winWidth;
		frameDescriptor.renderHeight = winHeight;
		frameDescriptor.camera = camera;
		frameDescriptor.outputBuffer = m_framebuffer;

		m_renderer->BeginFrame(frameDescriptor);
		DrawFrame();
		m_renderer->EndFrame();
		FrameMarkEnd(name.c_str());
		/* No present here: views render into their framebuffers, the editor
		 * presents exactly once in Editor::PostUpdate after drawing the UI */
	}
}

void WpEditor::Panels::AView::DrawFrame()
{
	m_renderer->DrawFrame();
}

std::pair<uint16_t, uint16_t> WpEditor::Panels::AView::GetSafeSize() const
{
	const float kTitleBarHeight = ImGui::GetFrameHeight(); // accounts for the imgui window title bar
	const auto& size = GetSize();
	return {
		static_cast<uint16_t>(size.x),
		static_cast<uint16_t>(std::max(0.0f, size.y - kTitleBarHeight))
	}; 
}

WpMaths::FVector2 WpEditor::Panels::AView::GetMousePosition() const
{
	const auto [mouseX, mouseY] = EDITOR_CONTEXT(inputManager)->GetMousePosition();
	return {
		static_cast<float>(mouseX) - m_position.x,
		static_cast<float>(mouseY) - m_position.y - ImGui::GetFrameHeight() // accounts for the imgui window title bar
	};
}

const WpCore::Rendering::SceneRenderer& WpEditor::Panels::AView::GetRenderer() const
{
	return *m_renderer.get();
}

WpCore::Rendering::SceneRenderer::SceneDescriptor WpEditor::Panels::AView::CreateSceneDescriptor()
{
	auto scene = GetScene();

	WPASSERT(scene, "No scene assigned to this view!");

	return {
		*scene
	};
}
