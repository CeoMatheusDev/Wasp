/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpEditor/Rendering/DebugModelRenderFeature.h"
#include "WpCore/Rendering/EngineDrawableDescriptor.h"
#include "WpRendering/Core/CompositeRenderer.h"

WpEditor::Rendering::DebugModelRenderFeature::DebugModelRenderFeature(
	WpRendering::Core::CompositeRenderer& p_renderer,
	WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
) :
	ARenderFeature(p_renderer, p_executionPolicy)
{
}

void WpEditor::Rendering::DebugModelRenderFeature::DrawModelWithSingleMaterial(WpRendering::Data::PipelineState p_pso, WpRendering::Resources::Model& p_model, WpRendering::Data::Material& p_material, const WpMaths::FMatrix4& p_modelMatrix)
{
	auto stateMask = p_material.GenerateStateMask();

	auto engineDrawableDescriptor = WpCore::Rendering::EngineDrawableDescriptor{
		p_modelMatrix,
		WpMaths::FMatrix4::Identity
	};

	for (auto mesh : p_model.GetMeshes())
	{
		WpRendering::Entities::Drawable element;
		element.mesh = *mesh;
		element.material = p_material;
		element.stateMask = stateMask;
		element.AddDescriptor(engineDrawableDescriptor);

		m_renderer.DrawEntity(p_pso, element);
	}
}
