/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include "WpEditor/Panels/AView.h"
#include "WpEditor/Core/CameraController.h"

namespace WpEditor::Panels
{
	class AViewControllable : public WpEditor::Panels::AView
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		AViewControllable(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Update the controllable view (Handle inputs)
		* @param p_deltaTime
		*/
		virtual void Update(float p_deltaTime) override;

		/**
		* Prepare the renderer for rendering
		*/
		virtual void InitFrame() override;

		/**
		* Reset the camera transform to its initial value
		*/
		virtual void ResetCameraTransform();

		/**
		* Returns the camera controller of the controllable view
		*/
		WpEditor::Core::CameraController& GetCameraController();

		/**
		* Returns the camera used by the camera controller
		*/
		virtual WpRendering::Entities::Camera* GetCamera() override;

		/**
		* Returns the grid color of the view
		*/
		const WpMaths::FVector3& GetGridColor() const;

		/**
		* Defines the grid color of the view
		* @param p_color
		*/
		void SetGridColor(const WpMaths::FVector3& p_color);

		/**
		* Reset the grid color to its initial value
		*/
		void ResetGridColor();

		/**
		* Set the camera clear color
		*/
		void ResetClearColor();

	protected:
		WpMaths::FVector3 m_gridColor;
		WpRendering::Entities::Camera m_camera;
		WpEditor::Core::CameraController m_cameraController;
	};
}