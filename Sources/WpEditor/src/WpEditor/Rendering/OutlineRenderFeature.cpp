/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <WpCore/Rendering/EngineDrawableDescriptor.h>
#include <WpCore/Rendering/SkinningUtils.h>
#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Rendering/DebugModelRenderFeature.h>
#include <WpEditor/Rendering/OutlineRenderFeature.h>
#include <WpEditor/Settings/EditorSettings.h>
#include <WpRendering/Utils/Conversions.h>

namespace
{
	constexpr uint32_t kStencilMask = 0xFF;
	constexpr int32_t kStencilReference = 1;
	constexpr std::string_view kOutlinePassName = "OUTLINE_PASS";
	const std::string kSkinningFeatureName = std::string{ WpCore::Rendering::SkinningUtils::kFeatureName };

	using MaterialList = WpCore::ECS::Components::CMaterialRenderer::MaterialList;

	WpCore::Resources::Material* FindMeshMaterial(
		WpTools::Utils::OptRef<const MaterialList> p_materials,
		uint32_t p_materialIndex
	)
	{
		if (!p_materials.has_value() || p_materialIndex >= kMaxMaterialCount)
		{
			return nullptr;
		}

		return p_materials->at(static_cast<size_t>(p_materialIndex));
	}

	WpCore::Resources::Material& ResolveOutlineMaterial(
		uint32_t p_materialIndex,
		std::string_view p_passName,
		WpTools::Utils::OptRef<const MaterialList> p_materials,
		WpCore::Resources::Material& p_fallbackMaterial
	)
	{
		auto* material = FindMeshMaterial(p_materials, p_materialIndex);
		if (material && material->IsValid() && material->HasPass(std::string{ p_passName }))
		{
			return *material;
		}

		return p_fallbackMaterial;
	}

	void ApplySkinningIfNeeded(
		WpRendering::Entities::Drawable& p_drawable,
		const WpCore::ECS::Components::CSkinnedMeshRenderer* p_skinnedRenderer,
		bool p_skinningEnabled,
		WpCore::Resources::Material& p_targetMaterial
	)
	{
		if (p_skinningEnabled)
		{
			WpCore::Rendering::SkinningUtils::ApplyToDrawable(
				p_drawable,
				*p_skinnedRenderer,
				&p_targetMaterial.GetFeatures()
			);
		}
	}
}

WpEditor::Rendering::OutlineRenderFeature::OutlineRenderFeature(
	WpRendering::Core::CompositeRenderer& p_renderer,
	WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
) :
	WpRendering::Features::ARenderFeature(p_renderer, p_executionPolicy)
{
	/* Stencil Fill Material */
	m_stencilFillMaterial.SetShader(EDITOR_CONTEXT(editorResources)->GetShader("OutlineFallback"));

	/* Outline Material */
	m_outlineMaterial.SetShader(EDITOR_CONTEXT(editorResources)->GetShader("OutlineFallback"));
}

void WpEditor::Rendering::OutlineRenderFeature::DrawOutline(
	WpCore::ECS::Actor& p_actor,
	const WpMaths::FVector4& p_color,
	float p_thickness
)
{
	DrawStencilPass(p_actor);
	DrawOutlinePass(p_actor, p_color, p_thickness);
}

void WpEditor::Rendering::OutlineRenderFeature::DrawStencilPass(WpCore::ECS::Actor& p_actor)
{
	auto pso = m_renderer.CreatePipelineState();

	pso.stencilTest = true;
	pso.stencilWriteMask = kStencilMask;
	pso.stencilFuncRef = kStencilReference;
	pso.stencilFuncMask = kStencilMask;
	pso.stencilOpFail = WpRendering::Types::EStencilOperation::REPLACE;
	pso.depthOpFail = WpRendering::Types::EStencilOperation::REPLACE;
	pso.bothOpFail = WpRendering::Types::EStencilOperation::REPLACE;
	pso.colorWriting.mask = 0x00;

	DrawActorToStencil(pso, p_actor);
}

void WpEditor::Rendering::OutlineRenderFeature::DrawOutlinePass(WpCore::ECS::Actor& p_actor, const WpMaths::FVector4& p_color, float p_thickness)
{
	auto pso = m_renderer.CreatePipelineState();

	pso.stencilTest = true;
	pso.stencilOpFail = WpRendering::Types::EStencilOperation::KEEP;
	pso.depthOpFail = WpRendering::Types::EStencilOperation::KEEP;
	pso.bothOpFail = WpRendering::Types::EStencilOperation::REPLACE;
	pso.stencilFuncOp = WpRendering::Types::ECompareFunction::NOT_EQUAL;
	pso.stencilFuncRef = kStencilReference;
	pso.stencilFuncMask = kStencilMask;
	pso.rasterizationMode = WpRendering::Types::ERasterizationMode::LINE;
	pso.lineWidthPow2 = WpRendering::Utils::FloatToPow2(p_thickness);

	DrawActorOutline(pso, p_actor, p_color);
}

void WpEditor::Rendering::OutlineRenderFeature::DrawActorToStencil(WpRendering::Data::PipelineState p_pso, WpCore::ECS::Actor& p_actor)
{
	if (p_actor.IsActive())
	{
		/* Render static mesh outline and bounding spheres */
		if (auto modelRenderer = p_actor.GetComponent<WpCore::ECS::Components::CModelRenderer>(); modelRenderer && modelRenderer->GetModel())
		{
			if (auto materialRenderer = p_actor.GetComponent<WpCore::ECS::Components::CMaterialRenderer>())
			{
				const auto skinnedRenderer = p_actor.GetComponent<WpCore::ECS::Components::CSkinnedMeshRenderer>();
				DrawModelToStencil(
					p_pso,
					p_actor.transform.GetWorldMatrix(),
					*modelRenderer->GetModel(),
					materialRenderer->GetMaterials(),
					skinnedRenderer
				);
			}
		}

		/* Render camera component outline */
		if (auto cameraComponent = p_actor.GetComponent<WpCore::ECS::Components::CCamera>(); cameraComponent)
		{
			auto translation = WpMaths::FMatrix4::Translation(p_actor.transform.GetWorldPosition());
			auto rotation = WpMaths::FQuaternion::ToMatrix4(p_actor.transform.GetWorldRotation());
			auto model = translation * rotation;
			DrawModelToStencil(p_pso, model, *EDITOR_CONTEXT(editorResources)->GetModel("Camera"));
		}

		if (auto reflectionProbeComponent = p_actor.GetComponent<WpCore::ECS::Components::CReflectionProbe>(); reflectionProbeComponent)
		{
			const auto translation = WpMaths::FMatrix4::Translation(
				p_actor.transform.GetWorldPosition() +
				reflectionProbeComponent->GetCapturePosition()
			);
			const auto rotation = WpMaths::FQuaternion::ToMatrix4(p_actor.transform.GetWorldRotation());
			const auto scale = WpMaths::FMatrix4::Scaling(
				WpMaths::FVector3::One * WpEditor::Settings::EditorSettings::ReflectionProbeScale
			);
			const auto model = translation * rotation * scale;
			DrawModelToStencil(p_pso, model, *EDITOR_CONTEXT(editorResources)->GetModel("Sphere"));
		}

		for (auto& child : p_actor.GetChildren())
		{
			DrawActorToStencil(p_pso, *child);
		}
	}
}

void WpEditor::Rendering::OutlineRenderFeature::DrawActorOutline(
	WpRendering::Data::PipelineState p_pso,
	WpCore::ECS::Actor& p_actor,
	const WpMaths::FVector4& p_color
)
{
	if (p_actor.IsActive())
	{
		if (auto modelRenderer = p_actor.GetComponent<WpCore::ECS::Components::CModelRenderer>(); modelRenderer && modelRenderer->GetModel())
		{
			if (auto materialRenderer = p_actor.GetComponent<WpCore::ECS::Components::CMaterialRenderer>())
			{
				const auto skinnedRenderer = p_actor.GetComponent<WpCore::ECS::Components::CSkinnedMeshRenderer>();
				DrawModelOutline(
					p_pso,
					p_actor.transform.GetWorldMatrix(),
					*modelRenderer->GetModel(),
					p_color,
					materialRenderer->GetMaterials(),
					skinnedRenderer
				);
			}
		}

		if (auto cameraComponent = p_actor.GetComponent<WpCore::ECS::Components::CCamera>(); cameraComponent)
		{
			auto translation = WpMaths::FMatrix4::Translation(p_actor.transform.GetWorldPosition());
			auto rotation = WpMaths::FQuaternion::ToMatrix4(p_actor.transform.GetWorldRotation());
			auto model = translation * rotation;
			DrawModelOutline(p_pso, model, *EDITOR_CONTEXT(editorResources)->GetModel("Camera"), p_color);
		}

		if (auto reflectionProbeComponent = p_actor.GetComponent<WpCore::ECS::Components::CReflectionProbe>(); reflectionProbeComponent)
		{
			const auto translation = WpMaths::FMatrix4::Translation(
				p_actor.transform.GetWorldPosition() +
				reflectionProbeComponent->GetCapturePosition()
			);
			const auto rotation = WpMaths::FQuaternion::ToMatrix4(p_actor.transform.GetWorldRotation());
			const auto scale = WpMaths::FMatrix4::Scaling(
				WpMaths::FVector3::One * WpEditor::Settings::EditorSettings::ReflectionProbeScale
			);
			const auto model = translation * rotation * scale;
			DrawModelOutline(p_pso, model, *EDITOR_CONTEXT(editorResources)->GetModel("Sphere"), p_color);
		}

		for (auto& child : p_actor.GetChildren())
		{
			DrawActorOutline(p_pso, *child, p_color);
		}
	}
}

void WpEditor::Rendering::OutlineRenderFeature::DrawModelToStencil(
	WpRendering::Data::PipelineState p_pso,
	const WpMaths::FMatrix4& p_worldMatrix,
	WpRendering::Resources::Model& p_model,
	WpTools::Utils::OptRef<const WpCore::ECS::Components::CMaterialRenderer::MaterialList> p_materials,
	const WpCore::ECS::Components::CSkinnedMeshRenderer* p_skinnedRenderer
)
{
	const std::string outlinePassName{ kOutlinePassName };
	const bool hasSkinning = WpCore::Rendering::SkinningUtils::IsSkinningActive(p_skinnedRenderer);

	for (auto mesh : p_model.GetMeshes())
	{
		const auto* originalMaterial = FindMeshMaterial(p_materials, mesh->GetMaterialIndex());
		auto& targetMaterial = ResolveOutlineMaterial(
			mesh->GetMaterialIndex(),
			outlinePassName,
			p_materials,
			m_stencilFillMaterial
		);
		const bool originalMaterialSupportsSkinning =
			!originalMaterial || originalMaterial->SupportsFeature(kSkinningFeatureName);
		const bool skinningEnabled =
			hasSkinning &&
			mesh->HasSkinningData() &&
			originalMaterialSupportsSkinning &&
			targetMaterial.SupportsFeature(kSkinningFeatureName);

		auto stateMask = targetMaterial.GenerateStateMask();

		auto engineDrawableDescriptor = WpCore::Rendering::EngineDrawableDescriptor{
			p_worldMatrix,
			WpMaths::FMatrix4::Identity
		};

		WpRendering::Entities::Drawable element;
		element.mesh = *mesh;
		element.material = targetMaterial;
		element.stateMask = stateMask;
		element.stateMask.depthTest = false;
		element.stateMask.colorWriting = false;
		element.pass = outlinePassName;

		element.AddDescriptor(engineDrawableDescriptor);
		ApplySkinningIfNeeded(element, p_skinnedRenderer, skinningEnabled, targetMaterial);

		m_renderer.DrawEntity(p_pso, element);
	}
}

void WpEditor::Rendering::OutlineRenderFeature::DrawModelOutline(
	WpRendering::Data::PipelineState p_pso,
	const WpMaths::FMatrix4& p_worldMatrix,
	WpRendering::Resources::Model& p_model,
	const WpMaths::FVector4& p_color,
	WpTools::Utils::OptRef<const WpCore::ECS::Components::CMaterialRenderer::MaterialList> p_materials,
	const WpCore::ECS::Components::CSkinnedMeshRenderer* p_skinnedRenderer
)
{
	const std::string outlinePassName{ kOutlinePassName };
	const bool hasSkinning = WpCore::Rendering::SkinningUtils::IsSkinningActive(p_skinnedRenderer);

	for (auto mesh : p_model.GetMeshes())
	{
		const auto* originalMaterial = FindMeshMaterial(p_materials, mesh->GetMaterialIndex());
		auto& targetMaterial = ResolveOutlineMaterial(
			mesh->GetMaterialIndex(),
			outlinePassName,
			p_materials,
			m_outlineMaterial
		);
		const bool originalMaterialSupportsSkinning =
			!originalMaterial || originalMaterial->SupportsFeature(kSkinningFeatureName);
		const bool skinningEnabled =
			hasSkinning &&
			mesh->HasSkinningData() &&
			originalMaterialSupportsSkinning &&
			targetMaterial.SupportsFeature(kSkinningFeatureName);

		// Set the outline color property if it exists
		if (targetMaterial.GetProperty("_OutlineColor"))
		{
			targetMaterial.SetProperty("_OutlineColor", p_color, true);
		}

		auto stateMask = targetMaterial.GenerateStateMask();

		auto engineDrawableDescriptor = WpCore::Rendering::EngineDrawableDescriptor{
			p_worldMatrix,
			WpMaths::FMatrix4::Identity
		};

		WpRendering::Entities::Drawable drawable;
		drawable.mesh = *mesh;
		drawable.material = targetMaterial;
		drawable.stateMask = stateMask;
		drawable.stateMask.depthTest = false;
		drawable.pass = outlinePassName;

		drawable.AddDescriptor(engineDrawableDescriptor);
		ApplySkinningIfNeeded(drawable, p_skinnedRenderer, skinningEnabled, targetMaterial);

		m_renderer.DrawEntity(p_pso, drawable);
	}
}
