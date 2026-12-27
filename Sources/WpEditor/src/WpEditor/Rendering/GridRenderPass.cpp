/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/


#include <WpDebug/Assertion.h>

#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Core/EditorResources.h>
#include <WpEditor/Rendering/DebugModelRenderFeature.h>
#include <WpEditor/Rendering/GridRenderPass.h>

#include <WpRendering/Features/DebugShapeRenderFeature.h>
#include <WpRendering/Utils/Profiling.h>

WpEditor::Rendering::GridRenderPass::GridRenderPass(WpRendering::Core::CompositeRenderer& p_renderer) :
	WpRendering::Core::ARenderPass(p_renderer)
{
	/* Grid Material */
	m_gridMaterial.SetShader(EDITOR_CONTEXT(editorResources)->GetShader("Grid"));
	m_gridMaterial.SetBlendable(true);
	m_gridMaterial.SetBackfaceCulling(false);
	m_gridMaterial.SetDepthWriting(false);
	m_gridMaterial.SetDepthTest(true);
}

void WpEditor::Rendering::GridRenderPass::Draw(WpRendering::Data::PipelineState p_pso)
{
	ZoneScoped;
	TracyGpuZone("GridRenderPass");

	WPASSERT(m_renderer.HasDescriptor<GridDescriptor>(), "Cannot find GridDescriptor attached to this renderer");
	WPASSERT(m_renderer.HasFeature<WpRendering::Features::DebugShapeRenderFeature>(), "Cannot find DebugShapeRenderFeature attached to this renderer");
	WPASSERT(m_renderer.HasFeature<WpEditor::Rendering::DebugModelRenderFeature>(), "Cannot find DebugModelRenderFeature attached to this renderer");

	auto& gridDescriptor = m_renderer.GetDescriptor<GridDescriptor>();
	auto& debugShapeRenderer = m_renderer.GetFeature<WpRendering::Features::DebugShapeRenderFeature>();

	auto pso = m_renderer.CreatePipelineState();

	constexpr float gridSize = 5000.0f;

	WpMaths::FMatrix4 model =
		WpMaths::FMatrix4::Translation({ gridDescriptor.viewPosition.x, 0.0f, gridDescriptor.viewPosition.z }) *
		WpMaths::FMatrix4::Scaling({ gridSize * 2.0f, 1.f, gridSize * 2.0f });

	m_gridMaterial.SetProperty("u_Color", gridDescriptor.gridColor);

	m_renderer.GetFeature<DebugModelRenderFeature>()
		.DrawModelWithSingleMaterial(pso, *EDITOR_CONTEXT(editorResources)->GetModel("Plane"), m_gridMaterial, model);

	constexpr float kLineWidth = 1.0f;

	debugShapeRenderer.DrawLine(pso, WpMaths::FVector3(-gridSize + gridDescriptor.viewPosition.x, 0.0f, 0.0f), WpMaths::FVector3(gridSize + gridDescriptor.viewPosition.x, 0.0f, 0.0f), WpMaths::FVector3::Right, kLineWidth);
	debugShapeRenderer.DrawLine(pso, WpMaths::FVector3(0.0f, -gridSize + gridDescriptor.viewPosition.y, 0.0f), WpMaths::FVector3(0.0f, gridSize + gridDescriptor.viewPosition.y, 0.0f), WpMaths::FVector3::Up, kLineWidth);
	debugShapeRenderer.DrawLine(pso, WpMaths::FVector3(0.0f, 0.0f, -gridSize + gridDescriptor.viewPosition.z), WpMaths::FVector3(0.0f, 0.0f, gridSize + gridDescriptor.viewPosition.z), WpMaths::FVector3::Forward, kLineWidth);
}
