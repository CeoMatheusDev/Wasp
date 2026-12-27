/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Graphics/Buffer.h>
#include <WpRendering/Graphics/Framebuffer.h>

#include <WpCore/Rendering/SceneRenderer.h>
#include <WpRendering/Core/CompositeRenderer.h>
#include <WpRendering/Entities/Camera.h>
#include <WpUI/Panels/PanelWindow.h>
#include <WpUI/Widgets/Visual/Image.h>

namespace WpEditor::Panels
{
	/**
	* Base class for any view
	*/
	class AView : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		AView(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Update the view
		* @param p_deltaTime
		*/
		virtual void Update(float p_deltaTime);

		/**
		* Custom implementation of the draw method
		*/
		void _Draw_Impl() override;

		/**
		* Prepare the renderer for rendering
		*/
		virtual void InitFrame();

		/**
		* Render the view
		*/
		void Render();

		/**
		* Draw the frame (m_renderer->Draw() if not overriden)
		* @note You don't need to begin/end frame inside of this method, as this is called after begin, and after end
		*/
		virtual void DrawFrame();

		/**
		* Returns the camera used by this view
		*/
		virtual WpRendering::Entities::Camera* GetCamera() = 0;

		/**
		* Returns the scene used by this view
		*/
		virtual WpCore::SceneSystem::Scene* GetScene() = 0;

		/**
		* Returns the size of the panel ignoring its titlebar height
		*/
		std::pair<uint16_t, uint16_t> GetSafeSize() const;

		/**
		* Returns the mouse position relative to the top-left corner of the rendered image
		* @note The position isn't clamped, so it can be outside of the view
		*/
		WpMaths::FVector2 GetMousePosition() const;

		/**
		* Returns the renderer used by this view
		*/
		const WpCore::Rendering::SceneRenderer& GetRenderer() const;

	protected:
		virtual WpCore::Rendering::SceneRenderer::SceneDescriptor CreateSceneDescriptor();

	protected:
		WpUI::Widgets::Visual::Image* m_image;

		WpMaths::FVector3 m_gridColor = WpMaths::FVector3 { 0.176f, 0.176f, 0.176f };

		WpRendering::Graphics::Framebuffer m_framebuffer;
		std::unique_ptr<WpCore::Rendering::SceneRenderer> m_renderer;
	};
}
