/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Entities/Camera.h>
#include <WpRendering/Features/DebugShapeRenderFeature.h>

#include <WpCore/ECS/Actor.h>
#include <WpCore/SceneSystem/SceneManager.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/Resources/Material.h>
#include <WpCore/ECS/Components/CAmbientBoxLight.h>
#include <WpCore/ECS/Components/CAmbientSphereLight.h>
#include <WpCore/Rendering/SceneRenderer.h>

#include "WpEditor/Core/Context.h"

namespace WpEditor::Rendering
{
	/**
	* Draw a gizmo
	*/
	class GizmoRenderFeature : public WpRendering::Features::ARenderFeature
	{
	public:
		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		*/
		GizmoRenderFeature(
			WpRendering::Core::CompositeRenderer& p_renderer,
			WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
		);

		/**
		* Render a gizmo at position
		* @param p_position
		* @param p_rotation
		* @param p_operation
		* @param p_pickable (Determine the shader to use to render the gizmo)
		* @param p_highlightedDirection
		*/
		void DrawGizmo(
			const WpMaths::FVector3& p_position,
			const WpMaths::FQuaternion& p_rotation,
			WpEditor::Core::EGizmoOperation p_operation,
			bool p_pickable,
			std::optional<WpEditor::Core::GizmoBehaviour::EDirection> p_highlightedDirection
		);

	private:
		WpCore::Resources::Material m_gizmoArrowMaterial;
		WpCore::Resources::Material m_gizmoBallMaterial;
	};
}