/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cstdint>
#include <format>
#include <string>

#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Rendering/EngineBufferRenderFeature.h>
#include <WpCore/Rendering/EngineDrawableDescriptor.h>
#include <WpCore/Rendering/ShadowRenderPass.h>
#include <WpCore/Rendering/SkinningUtils.h>
#include <WpCore/ResourceManagement/ShaderManager.h>

#include <WpDebug/Logger.h>
#include <WpRendering/Features/LightingRenderFeature.h>
#include <WpRendering/Utils/Profiling.h>

const std::string kShadowPassName = "SHADOW_PASS";
const std::string kSkinningFeatureName = std::string{ WpCore::Rendering::SkinningUtils::kFeatureName };

WpCore::Rendering::ShadowRenderPass::ShadowRenderPass(WpRendering::Core::CompositeRenderer& p_renderer) :
	WpRendering::Core::ARenderPass(p_renderer)
{
	const auto shadowShader = WPSERVICE(WpCore::ResourceManagement::ShaderManager).GetResource(":Shaders\\ShadowFallback.wpfx");
	WPASSERT(shadowShader, "Cannot find the shadow shader");

	m_shadowMaterial.SetShader(shadowShader);
	// No need to update the material settings, as its generated state mask will be overridden anyway.
}

void WpCore::Rendering::ShadowRenderPass::Draw(WpRendering::Data::PipelineState p_pso)
{
	ZoneScoped;
	TracyGpuZone("ShadowRenderPass");

	using namespace WpCore::Rendering;

	WPASSERT(m_renderer.HasDescriptor<SceneRenderer::SceneDescriptor>(), "Cannot find SceneDescriptor attached to this renderer");
	WPASSERT(m_renderer.HasFeature<WpCore::Rendering::EngineBufferRenderFeature>(), "Cannot find EngineBufferRenderFeature attached to this renderer");
	WPASSERT(m_renderer.HasDescriptor<WpRendering::Features::LightingRenderFeature::LightingDescriptor>(), "Cannot find LightingDescriptor attached to this renderer");

	auto& engineBufferRenderFeature = m_renderer.GetFeature<WpCore::Rendering::EngineBufferRenderFeature>();
	auto& lightingDescriptor = m_renderer.GetDescriptor<WpRendering::Features::LightingRenderFeature::LightingDescriptor>();

	auto& sceneDescriptor = m_renderer.GetDescriptor<SceneRenderer::SceneDescriptor>();
	auto& frameDescriptor = m_renderer.GetFrameDescriptor();
	auto& scene = sceneDescriptor.scene;

	auto pso = m_renderer.CreatePipelineState();

	/* One shadow map per frame, so exactly one light is rendered into it: the one
	 * FindShadowMapOwner picks. Rendering every caster into the same depth buffer
	 * (what happened before) left it holding the last caster's depth while the
	 * receiving materials were given the first caster's light-space matrix. */
	const auto shadowMapOwner = WpRendering::Features::FindShadowMapOwner(lightingDescriptor.lights);

	if (!shadowMapOwner)
	{
		if (auto output = frameDescriptor.outputBuffer)
		{
			output.value().Bind();
		}

		m_renderer.SetViewport(0, 0, frameDescriptor.renderWidth, frameDescriptor.renderHeight);
		return;
	}

	if (!m_warnedAboutExtraShadowCasters)
	{
		uint32_t casterCount = 0;

		for (auto lightReference : lightingDescriptor.lights)
		{
			if (lightReference.get().castShadows)
			{
				++casterCount;
			}
		}

		if (casterCount > 1)
		{
			WPLOG_WARNING(std::format(
				"{} lights cast shadows but only one shadow map is supported: the first directional caster is used, the others are lit without shadows",
				casterCount
			));

			m_warnedAboutExtraShadowCasters = true;
		}
	}

	auto& light = shadowMapOwner.value();

	light.PrepareForShadowRendering(frameDescriptor);

	engineBufferRenderFeature.SetCamera(light.shadowCamera.value());

	light.shadowBuffer->Bind();
	m_renderer.SetViewport(0, 0, light.shadowMapResolution, light.shadowMapResolution);
	m_renderer.Clear(true, true, true);
	_DrawShadows(pso, scene);
	light.shadowBuffer->Unbind();

	engineBufferRenderFeature.SetCamera(frameDescriptor.camera.value());

	if (auto output = frameDescriptor.outputBuffer)
	{
		output.value().Bind();
	}

	m_renderer.SetViewport(0, 0, frameDescriptor.renderWidth, frameDescriptor.renderHeight);
}

void WpCore::Rendering::ShadowRenderPass::_DrawShadows(
	WpRendering::Data::PipelineState p_pso,
	WpCore::SceneSystem::Scene& p_scene
)
{
	using namespace WpCore::Rendering;

	for (auto modelRenderer : p_scene.GetFastAccessComponents().modelRenderers)
	{
		auto& actor = modelRenderer->owner;

		if (actor.IsActive())
		{
			if (auto model = modelRenderer->GetModel())
			{
				if (auto materialRenderer = modelRenderer->owner.GetComponent<WpCore::ECS::Components::CMaterialRenderer>())
				{
					if (!materialRenderer->HasVisibilityFlags(EVisibilityFlags::SHADOW))
					{
						continue;
					}

					const auto skinnedRenderer = actor.template GetComponent<WpCore::ECS::Components::CSkinnedMeshRenderer>();
					const bool hasSkinning = SkinningUtils::IsSkinningActive(skinnedRenderer);

					const auto& materials = materialRenderer->GetMaterials();
					const auto& modelMatrix = actor.transform.GetWorldMatrix();

					for (auto mesh : model->GetMeshes())
					{
						if (auto material = materials.at(mesh->GetMaterialIndex()); material && material->IsValid() && material->IsShadowCaster())
						{
							// Skinning is only applied if the original material explicitly supports it.
							const bool skinningEnabled = hasSkinning && material->SupportsFeature(kSkinningFeatureName);

							// If the material has a shadow pass, use it. Otherwise, use the shadow fallback.
							auto& targetMaterial =
								material->HasPass(kShadowPassName) ?
								*material :
								m_shadowMaterial;

							WpRendering::Entities::Drawable drawable;
							drawable.mesh = *mesh;
							drawable.material = targetMaterial;

							// Generate the state mask for the target material, and override
							// its properties to ensure the shadow pass is rendered correctly.
							drawable.stateMask = targetMaterial.GenerateStateMask();
							drawable.stateMask.blendable = false; // The shadow pass should never use blending.
							drawable.stateMask.depthTest = true; // The shadow pass should always use depth test.
							drawable.stateMask.colorWriting = false; // The shadow pass should never write color.
							drawable.stateMask.depthWriting = true; // The shadow pass should always write depth.

							// No front/backface culling for shadow pass (aka: two-sided shadow pass).
							// A "two-sided" shadow pass setting could be added in the future to change this behavior.
							drawable.stateMask.frontfaceCulling = false;
							drawable.stateMask.backfaceCulling = false;

							drawable.pass = kShadowPassName;

							drawable.AddDescriptor<EngineDrawableDescriptor>({
								modelMatrix,
								materialRenderer->GetUserMatrix()
							});

							if (skinningEnabled && targetMaterial.SupportsFeature(kSkinningFeatureName))
							{
								SkinningUtils::ApplyToDrawable(drawable, *skinnedRenderer, &targetMaterial.GetFeatures());
							}

							m_renderer.DrawEntity(p_pso, drawable);
						}
					}
				}
			}
		}
	}
}
