/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <ranges>
#include <string>

#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <WpCore/Rendering/EngineDrawableDescriptor.h>
#include <WpCore/Rendering/FramebufferUtil.h>
#include <WpCore/Rendering/SkinningDrawableDescriptor.h>
#include <WpCore/Rendering/SkinningUtils.h>

#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Rendering/DebugModelRenderFeature.h>
#include <WpEditor/Rendering/DebugSceneRenderer.h>
#include <WpEditor/Rendering/PickingRenderPass.h>
#include <WpEditor/Settings/EditorSettings.h>

#include <WpRendering/Utils/Profiling.h>

namespace
{
	const std::string kPickingPassName = "PICKING_PASS";
	const std::string kSkinningFeatureName = std::string{ WpCore::Rendering::SkinningUtils::kFeatureName };

	void PreparePickingMaterial(
		const WpCore::ECS::Actor& p_actor,
		WpRendering::Data::Material& p_material,
		const std::string& p_uniformName = "_PickingColor"
	)
	{
		uint32_t actorID = static_cast<uint32_t>(p_actor.GetID());

		auto bytes = reinterpret_cast<uint8_t*>(&actorID);
		auto color = WpMaths::FVector4{ bytes[0] / 255.0f, bytes[1] / 255.0f, bytes[2] / 255.0f, 1.0f };

		// Set the picking color property if it exists
		if (p_material.GetProperty(p_uniformName))
		{
			p_material.SetProperty(p_uniformName, color, true);
		}
	}
}

WpEditor::Rendering::PickingRenderPass::PickingRenderPass(WpRendering::Core::CompositeRenderer& p_renderer) :
	WpRendering::Core::ARenderPass(p_renderer),
	m_actorPickingFramebuffer("ActorPicking")
{
	WpCore::Rendering::FramebufferUtil::SetupFramebuffer(
		m_actorPickingFramebuffer, 1, 1, true, false, false
	);

	/* Light Material */
	m_lightMaterial.SetShader(EDITOR_CONTEXT(editorResources)->GetShader("Billboard"));
	m_lightMaterial.SetDepthTest(false);

	/* Gizmo Pickable Material */
	m_gizmoPickingMaterial.SetShader(EDITOR_CONTEXT(editorResources)->GetShader("Gizmo"));
	m_gizmoPickingMaterial.SetGPUInstances(3);
	m_gizmoPickingMaterial.SetProperty("u_IsBall", false);
	m_gizmoPickingMaterial.SetProperty("u_IsPickable", true);
	m_gizmoPickingMaterial.SetDepthTest(true);

	m_reflectionProbeMaterial.SetShader(EDITOR_CONTEXT(editorResources)->GetShader("PickingFallback"));
	m_reflectionProbeMaterial.SetDepthTest(false);

	/* Picking Material */
	m_actorPickingFallbackMaterial.SetShader(EDITOR_CONTEXT(editorResources)->GetShader("PickingFallback"));
}

WpEditor::Rendering::PickingRenderPass::PickingResult WpEditor::Rendering::PickingRenderPass::ReadbackPickingResult(
	const WpCore::SceneSystem::Scene& p_scene,
	uint32_t p_x,
	uint32_t p_y
)
{
	const auto pixelData = m_actorPickingFramebuffer.ReadPixels(
		WpMaths::FVector2{ static_cast<float>(p_x), static_cast<float>(p_y) },
		WpMaths::FVector2{ 1.0f, 1.0f },
		WpRendering::Types::EPixelDataFormat::RGB,
		WpRendering::Types::EPixelDataType::UNSIGNED_BYTE
	);

	uint8_t pixel[3] = { 0, 0, 0 };
	if (pixelData.size() >= 3)
	{
		pixel[0] = pixelData[0];
		pixel[1] = pixelData[1];
		pixel[2] = pixelData[2];
	}

	uint32_t actorID = (0 << 24) | (pixel[2] << 16) | (pixel[1] << 8) | (pixel[0] << 0);
	auto actorUnderMouse = p_scene.FindActorByID(actorID);

	if (actorUnderMouse)
	{
		return WpTools::Utils::OptRef(*actorUnderMouse);
	}
	else if (
		pixel[0] == 255 &&
		pixel[1] == 255 &&
		pixel[2] >= 252 &&
		pixel[2] <= 254
		)
	{
		return static_cast<WpEditor::Core::GizmoBehaviour::EDirection>(pixel[2] - 252);
	}

	return std::nullopt;
}

void WpEditor::Rendering::PickingRenderPass::Draw(WpRendering::Data::PipelineState p_pso)
{
	ZoneScoped;
	TracyGpuZone("PickingRenderPass");

	using namespace WpCore::Rendering;

	WPASSERT(m_renderer.HasDescriptor<SceneRenderer::SceneDescriptor>(), "Cannot find SceneDescriptor attached to this renderer");
	WPASSERT(m_renderer.HasDescriptor<DebugSceneRenderer::DebugSceneDescriptor>(), "Cannot find DebugSceneDescriptor attached to this renderer");

	auto& sceneDescriptor = m_renderer.GetDescriptor<SceneRenderer::SceneDescriptor>();
	auto& debugSceneDescriptor = m_renderer.GetDescriptor<DebugSceneRenderer::DebugSceneDescriptor>();
	auto& frameDescriptor = m_renderer.GetFrameDescriptor();
	auto& scene = sceneDescriptor.scene;

	m_actorPickingFramebuffer.Resize(frameDescriptor.renderWidth, frameDescriptor.renderHeight);

	m_actorPickingFramebuffer.Bind();
	
	auto pso = m_renderer.CreatePipelineState();

	m_renderer.Clear(true, true, true);

	DrawPickableModels(pso, scene);
	DrawPickableCameras(pso, scene);
	DrawPickableReflectionProbes(pso, scene);
	DrawPickableLights(pso, scene);

	// Clear depth, gizmos are rendered on top of everything else
	m_renderer.Clear(false, true, false);

	if (debugSceneDescriptor.selectedActor)
	{
		auto& selectedActor = debugSceneDescriptor.selectedActor.value();

		DrawPickableGizmo(
			pso,
			selectedActor.transform.GetWorldPosition(),
			selectedActor.transform.GetWorldRotation(),
			debugSceneDescriptor.gizmoOperation
		);
	}

	m_actorPickingFramebuffer.Unbind();

	if (auto output = frameDescriptor.outputBuffer)
	{
		output.value().Bind();
	}
}

void WpEditor::Rendering::PickingRenderPass::DrawPickableModels(
	WpRendering::Data::PipelineState p_pso,
	WpCore::SceneSystem::Scene& p_scene
)
{
	const auto& filteredDrawables = m_renderer.GetDescriptor<WpCore::Rendering::SceneRenderer::SceneFilteredDrawablesDescriptor>();

	auto drawPickableModels = [&](auto drawables) {
		for (auto& drawable : drawables)
		{
			const auto& actor = drawable.template GetDescriptor<WpCore::Rendering::SceneRenderer::SceneDrawableDescriptor>().actor;
			const auto skinnedRenderer = actor.template GetComponent<WpCore::ECS::Components::CSkinnedMeshRenderer>();
			const bool hasSkinningDescriptor = drawable.template HasDescriptor<WpCore::Rendering::SkinningDrawableDescriptor>();
			const bool skinningEnabled = hasSkinningDescriptor &&
				skinnedRenderer &&
				m_actorPickingFallbackMaterial.SupportsFeature(kSkinningFeatureName);

			if (skinningEnabled)
			{
				auto& targetMaterial = m_actorPickingFallbackMaterial;

				PreparePickingMaterial(actor, targetMaterial);

				WpRendering::Entities::Drawable finalDrawable = drawable;
				finalDrawable.material = &targetMaterial;
				finalDrawable.stateMask = targetMaterial.GenerateStateMask();
				finalDrawable.stateMask.frontfaceCulling = false;
				finalDrawable.stateMask.backfaceCulling = false;
				finalDrawable.pass = kPickingPassName;

				WpCore::Rendering::SkinningUtils::ApplyToDrawable(finalDrawable, *skinnedRenderer, &targetMaterial.GetFeatures());
				m_renderer.DrawEntity(p_pso, finalDrawable);
				continue;
			}

			auto& targetMaterial =
				drawable.material &&
				drawable.material->IsValid() &&
				drawable.material->HasPass(kPickingPassName) ?
				drawable.material.value() :
				m_actorPickingFallbackMaterial;

			PreparePickingMaterial(actor, targetMaterial);

			WpRendering::Entities::Drawable finalDrawable = drawable;
			finalDrawable.material = &targetMaterial;
			finalDrawable.stateMask = targetMaterial.GenerateStateMask();
			finalDrawable.stateMask.frontfaceCulling = false;
			finalDrawable.stateMask.backfaceCulling = false;
			finalDrawable.pass = kPickingPassName;
			finalDrawable.featureSetOverride = std::nullopt;

			m_renderer.DrawEntity(p_pso, finalDrawable);
		}
	};

	drawPickableModels(filteredDrawables.opaques | std::views::values);
	drawPickableModels(filteredDrawables.transparents | std::views::values);
	drawPickableModels(filteredDrawables.ui | std::views::values);
}

void WpEditor::Rendering::PickingRenderPass::DrawPickableCameras(
	WpRendering::Data::PipelineState p_pso,
	WpCore::SceneSystem::Scene& p_scene
)
{
	for (auto camera : p_scene.GetFastAccessComponents().cameras)
	{
		auto& actor = camera->owner;

		if (actor.IsActive())
		{
			PreparePickingMaterial(actor, m_actorPickingFallbackMaterial);
			auto& cameraModel = *EDITOR_CONTEXT(editorResources)->GetModel("Camera");
			auto translation = WpMaths::FMatrix4::Translation(actor.transform.GetWorldPosition());
			auto rotation = WpMaths::FQuaternion::ToMatrix4(actor.transform.GetWorldRotation());
			auto modelMatrix = translation * rotation;

			m_renderer.GetFeature<DebugModelRenderFeature>()
				.DrawModelWithSingleMaterial(p_pso, cameraModel, m_actorPickingFallbackMaterial, modelMatrix);
		}
	}
}

void WpEditor::Rendering::PickingRenderPass::DrawPickableReflectionProbes(WpRendering::Data::PipelineState p_pso, WpCore::SceneSystem::Scene& p_scene)
{
	for (auto reflectionProbe : p_scene.GetFastAccessComponents().reflectionProbes)
	{
		auto& actor = reflectionProbe->owner;

		if (actor.IsActive())
		{
			PreparePickingMaterial(actor, m_reflectionProbeMaterial);
			auto& reflectionProbeModel = *EDITOR_CONTEXT(editorResources)->GetModel("Sphere");
			const auto translation = WpMaths::FMatrix4::Translation(
				actor.transform.GetWorldPosition() +
				reflectionProbe->GetCapturePosition()
			);
			const auto rotation = WpMaths::FQuaternion::ToMatrix4(actor.transform.GetWorldRotation());
			const auto scaling = WpMaths::FMatrix4::Scaling(
				WpMaths::FVector3::One * WpEditor::Settings::EditorSettings::ReflectionProbeScale
			);
			auto modelMatrix = translation * rotation * scaling;

			m_renderer.GetFeature<DebugModelRenderFeature>()
				.DrawModelWithSingleMaterial(p_pso, reflectionProbeModel, m_reflectionProbeMaterial, modelMatrix);
		}
	}
}

void WpEditor::Rendering::PickingRenderPass::DrawPickableLights(
	WpRendering::Data::PipelineState p_pso,
	WpCore::SceneSystem::Scene& p_scene
)
{
	if (Settings::EditorSettings::LightBillboardScale > 0.001f)
	{
		m_renderer.Clear(false, true, false);

		m_lightMaterial.SetProperty("u_Scale", Settings::EditorSettings::LightBillboardScale * 0.1f);

		for (auto light : p_scene.GetFastAccessComponents().lights)
		{
			auto& actor = light->owner;

			if (actor.IsActive())
			{
				PreparePickingMaterial(actor, m_lightMaterial, "u_Diffuse");
				auto& lightModel = *EDITOR_CONTEXT(editorResources)->GetModel("Vertical_Plane");
				auto modelMatrix = WpMaths::FMatrix4::Translation(actor.transform.GetWorldPosition());

				m_renderer.GetFeature<DebugModelRenderFeature>()
					.DrawModelWithSingleMaterial(p_pso, lightModel, m_lightMaterial, modelMatrix);
			}
		}
	}
}

void WpEditor::Rendering::PickingRenderPass::DrawPickableGizmo(
	WpRendering::Data::PipelineState p_pso,
	const WpMaths::FVector3& p_position,
	const WpMaths::FQuaternion& p_rotation,
	WpEditor::Core::EGizmoOperation p_operation
)
{
	auto modelMatrix =
		WpMaths::FMatrix4::Translation(p_position) *
		WpMaths::FQuaternion::ToMatrix4(WpMaths::FQuaternion::Normalize(p_rotation));

	auto arrowModel = EDITOR_CONTEXT(editorResources)->GetModel("Arrow_Picking");

	m_renderer.GetFeature<DebugModelRenderFeature>()
		.DrawModelWithSingleMaterial(p_pso, *arrowModel, m_gizmoPickingMaterial, modelMatrix);
}
