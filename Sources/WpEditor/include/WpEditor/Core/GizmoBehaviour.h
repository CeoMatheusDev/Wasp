/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpMaths/FTransform.h>
#include <WpMaths/FVector2.h>

#include <WpCore/ECS/Actor.h>

namespace WpEditor::Core
{
	enum class EGizmoOperation
	{
		TRANSLATE,
		ROTATE,
		SCALE
	};

	/* Handle gizmo behaviours */
	class GizmoBehaviour
	{
	public:
		enum class EDirection
		{
			X,
			Y,
			Z
		};
		
		/**
		* Returns true if the snapping behaviour is enabled
		*/
		bool IsSnappedBehaviourEnabled() const;

		/**
		* Starts the gizmo picking behaviour for the given target in the given direction
		* @param p_actor
		* @param p_cameraPosition
		* @param p_operation
		* @param p_direction
		*/
		void StartPicking(WpCore::ECS::Actor& p_target, const WpMaths::FVector3& p_cameraPosition, EGizmoOperation p_operation, EDirection p_direction);

		/**
		* Stops the gizmo picking behaviour
		*/
		void StopPicking();

		/**
		* Handle the current behaviour
		* @param p_viewMatrix
		* @param p_projectionMatrix
		* @param p_cameraPosition
		* @param p_viewSize
		*/
		void ApplyOperation(const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector3& p_cameraPosition, const WpMaths::FVector2& p_viewSize);

		/**
		* Set the given mouse position as the current mouse position and update the previous mouse position
		* @param p_mousePosition
		*/
		void SetCurrentMouse(const WpMaths::FVector2& p_mousePosition);

		/**
		* Returns true if the gizmo is currently picked
		*/
		bool IsPicking() const;

		/**
		* Returns the current operation direction
		*/
		EDirection GetDirection() const;

		/**
		* Returns the mouse origin and direction in World Space
                * @param p_mousePos
		* @param p_viewMatrix
		* @param p_projectionMatrix
		* @param p_viewSize
		*/
		WpMaths::FVector3 GetMouseRay(const WpMaths::FVector2& p_mousePos, const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector2& p_viewSize);

	private:
		/**
		* Returns the global direction matching with the current m_direction
		*/
		WpMaths::FVector3 GetFakeDirection() const;

		/**
		* Returns the actual direction of the target matching with the current m_direction
		* @param p_relative (If true, the direction depends on hierarchy)
		*/
		WpMaths::FVector3 GetRealDirection(bool p_relative = false) const;

		/**
		* Returns the 3D vector of the arrow projected to the screen
		* @param p_viewMatrix
		* @param p_projectionMatrix
		* @param p_viewSize
		*/
		WpMaths::FVector2 GetScreenDirection(const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector2& p_viewSize) const;

		WpMaths::FVector3 IntersectRayWithAxis(const WpMaths::FVector3& rayOrigin, const WpMaths::FVector3& rayDirection, const WpMaths::FVector3& axisOrigin, const WpMaths::FVector3& axisDirection) const;
		WpMaths::FVector3 RaycastToAxis(const WpMaths::FMatrix4& viewMatrix,
			const WpMaths::FMatrix4& projectionMatrix, const WpMaths::FVector2& viewSize,
			const WpMaths::FVector3& axisDirection, const WpMaths::FVector2& mousePosition) const;
		/**
		* Handle the translation behaviour
		* @param p_viewMatrix
		* @param p_projectionMatrix
		* @param p_cameraPosition
		* @param p_viewSize
		*/
		void ApplyTranslation(const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector3& p_cameraPosition, const WpMaths::FVector2& p_viewSize);

		/**
		* Handle the rotation behaviour
		* @param p_viewMatrix
		* @param p_projectionMatrix
		* @param p_viewSize
		*/
		void ApplyRotation(const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector2& p_viewSize) const;

		/**
		* Handle the scale behaviour
		* @param p_viewMatrix
		* @param p_projectionMatrix
		* @param p_cameraPosition
		* @param p_viewSize
		*/
		void ApplyScale(const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector3& p_cameraPosition, const WpMaths::FVector2& p_viewSize);

	private:
		bool m_firstMouse = true;
		bool m_firstPick = true;
		float m_distanceToActor = 0.0f;
		WpCore::ECS::Actor* m_target = nullptr;
		EGizmoOperation m_currentOperation;
		EDirection m_direction;
		WpMaths::FTransform m_originalTransform;
		WpMaths::FVector3 m_initialOffset;
		WpMaths::FVector2 m_originMouse;
		WpMaths::FVector2 m_currentMouse;
		WpMaths::FVector2 m_screenDirection;
	};
}
