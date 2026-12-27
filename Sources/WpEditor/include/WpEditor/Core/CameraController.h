/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <queue>

#include <WpWindowing/Inputs/InputManager.h>
#include <WpWindowing/Window.h>
#include <WpRendering/Entities/Camera.h>

#include "WpEditor/Panels/Hierarchy.h"
#include "WpEditor/Panels/AView.h"

namespace WpEditor::Core
{
	/**
	* A simple camera controller used to navigate into views
	*/
	class CameraController
	{
	public:
		/**
		* Constructor
		* @param p_view
		* @param p_camera
		*/
		CameraController(
			WpEditor::Panels::AView& p_view,
			WpRendering::Entities::Camera& p_camera
		);

		/**
		* Handle mouse and keyboard inputs
		* @parma p_deltaTime
		*/
		void HandleInputs(float p_deltaTime);

		/**
		* Asks the camera to move to the target actor
		* @param p_target
		*/
		void MoveToTarget(WpCore::ECS::Actor& p_target);

		/**
		* Defines the speed of the camera
		* @param p_speed
		*/
		void SetSpeed(float p_speed);

		/**
		* Returns the camera speed
		*/
		float GetSpeed() const;

		/**
		* Defines the position of the camera
		* @param p_position
		*/
		void SetPosition(const WpMaths::FVector3& p_position);

		/**
		* Defines the rotation of the camera
		* @param p_rotation
		*/
		void SetRotation(const WpMaths::FQuaternion& p_rotation);

		/**
		* Returns the position of the camera
		*/
		const WpMaths::FVector3& GetPosition() const;

		/**
		* Returns the position of the camera
		*/
		const WpMaths::FQuaternion& GetRotation() const;

		/**
		* Returns true if the right mouse click is being pressed
		*/
		bool IsRightMousePressed() const;

		/**
		* Returns true if the camera controller is currently operating
		*/
		bool IsOperating() const;

		/**
		* Lock the target actor to the given actor.
		* @note Usefull to force orbital camera or camera focus to target a specific actor
		* @param p_actor
		*/
		void LockTargetActor(WpCore::ECS::Actor& p_actor);

		/**
		* Removes any locked actor
		*/
		void UnlockTargetActor();

	private:
		std::optional<std::reference_wrapper<WpCore::ECS::Actor>> GetTargetActor() const;
		void HandleCameraPanning(const WpMaths::FVector2& p_mouseOffset, bool p_firstMouse);
		void HandleCameraOrbit(WpCore::ECS::Actor& p_target, const WpMaths::FVector2& p_mouseOffset, bool p_firstMouse);
		void HandleCameraFPSMouse(const WpMaths::FVector2& p_mouseOffset, bool p_firstMouse);

		void HandleCameraZoom();
		void HandleCameraFPSKeyboard(float p_deltaTime);
		void HandleMousePressed();
		void HandleMouseReleased();

	private:
		WpWindowing::Inputs::InputManager& m_inputManager;
		WpWindowing::Window& m_window;
		WpEditor::Panels::AView& m_view;
		WpRendering::Entities::Camera& m_camera;

		std::queue<std::tuple<WpMaths::FVector3, WpMaths::FQuaternion>> m_cameraDestinations;

		bool m_leftMousePressed = false;
		bool m_middleMousePressed = false;
		bool m_rightMousePressed = false;

		WpMaths::FVector3 m_targetSpeed;
		WpMaths::FVector3 m_currentMovementSpeed;

		WpMaths::FTransform* m_orbitTarget = nullptr;
		WpMaths::FVector3 m_orbitStartOffset;
		bool m_firstMouse = true;
		double m_lastMousePosX = 0.0;
		double m_lastMousePosY = 0.0;
		WpMaths::FVector3 m_ypr;
		float m_mouseSensitivity = 0.12f;
		float m_cameraDragSpeed = 0.03f;
		float m_cameraOrbitSpeed = 0.5f;
		float m_cameraMoveSpeed = 15.0f;
		float m_focusDistance = 15.0f;
		float m_focusLerpCoefficient = 8.0f;

		std::optional<std::reference_wrapper<WpCore::ECS::Actor>> m_lockedActor = std::nullopt;
	};
}