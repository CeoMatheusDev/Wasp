/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Components/CCamera.h>
#include <WpCore/ECS/Components/CPhysicalBox.h>
#include <WpCore/ECS/Components/CPhysicalSphere.h>
#include <WpCore/ECS/Components/CPhysicalCapsule.h>
#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/ECS/Components/CPointLight.h>
#include <WpCore/ECS/Components/CDirectionalLight.h>
#include <WpCore/ECS/Components/CSpotLight.h>

#include <WpRendering/Features/DebugShapeRenderFeature.h>

#include <WpDebug/Assertion.h>

#include "WpEditor/Rendering/DebugModelRenderFeature.h"
#include "WpEditor/Rendering/DebugSceneRenderer.h"
#include "WpEditor/Core/EditorResources.h"
#include "WpEditor/Panels/AView.h"
#include "WpEditor/Settings/EditorSettings.h"
#include "WpEditor/Core/GizmoBehaviour.h"
#include "WpEditor/Core/EditorActions.h"
#include "WpEditor/Rendering/GizmoRenderFeature.h"

WpEditor::Rendering::GizmoRenderFeature::GizmoRenderFeature(
	WpRendering::Core::CompositeRenderer& p_renderer,
	WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
) :
	WpRendering::Features::ARenderFeature(p_renderer, p_executionPolicy)
{
	/* Gizmo Arrow Material */
	m_gizmoArrowMaterial.SetShader(EDITOR_CONTEXT(editorResources)->GetShader("Gizmo"));
	m_gizmoArrowMaterial.SetGPUInstances(3);
	m_gizmoArrowMaterial.SetProperty("u_IsBall", false);
	m_gizmoArrowMaterial.SetProperty("u_IsPickable", false);

	/* Gizmo Ball Material */
	m_gizmoBallMaterial.SetShader(EDITOR_CONTEXT(editorResources)->GetShader("Gizmo"));
	m_gizmoBallMaterial.SetProperty("u_IsBall", true);
	m_gizmoBallMaterial.SetProperty("u_IsPickable", false);
}

std::string GetArrowModelName(WpEditor::Core::EGizmoOperation p_operation)
{
	using namespace WpEditor::Core;

	switch (p_operation)
	{
		default:
		case EGizmoOperation::TRANSLATE: return "Arrow_Translate";
		case EGizmoOperation::ROTATE: return "Arrow_Rotate";
		case EGizmoOperation::SCALE: return "Arrow_Scale";
	}
}

int GetAxisIndexFromDirection(std::optional<WpEditor::Core::GizmoBehaviour::EDirection> p_direction)
{
	return p_direction ? static_cast<int>(p_direction.value()) : -1;
}

void WpEditor::Rendering::GizmoRenderFeature::DrawGizmo(
	const WpMaths::FVector3& p_position,
	const WpMaths::FQuaternion& p_rotation,
	WpEditor::Core::EGizmoOperation p_operation,
	bool p_pickable,
	std::optional<WpEditor::Core::GizmoBehaviour::EDirection> p_highlightedDirection
)
{
	auto pso = m_renderer.CreatePipelineState();

	auto modelMatrix =
		WpMaths::FMatrix4::Translation(p_position) *
		WpMaths::FQuaternion::ToMatrix4(WpMaths::FQuaternion::Normalize(p_rotation));

	if (auto sphereModel = EDITOR_CONTEXT(editorResources)->GetModel("Sphere"))
	{
		auto sphereModelMatrix = modelMatrix * WpMaths::FMatrix4::Scaling({ 0.1f, 0.1f, 0.1f });

		m_renderer.GetFeature<DebugModelRenderFeature>()
		.DrawModelWithSingleMaterial(
			pso,
			*sphereModel,
			m_gizmoBallMaterial,
			sphereModelMatrix
		);
	}
	
	auto arrowModelName = GetArrowModelName(p_operation);

	if (auto arrowModel = EDITOR_CONTEXT(editorResources)->GetModel(arrowModelName))
	{
		const auto axisIndex = GetAxisIndexFromDirection(p_highlightedDirection);
		m_gizmoArrowMaterial.SetProperty("u_HighlightedAxis", axisIndex);

		m_renderer.GetFeature<DebugModelRenderFeature>()
		.DrawModelWithSingleMaterial(
			pso,
			*arrowModel,
			m_gizmoArrowMaterial,
			modelMatrix
		);
	}
}
