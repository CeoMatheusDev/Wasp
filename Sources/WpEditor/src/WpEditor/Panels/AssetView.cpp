/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/


#include <WpCore/ECS/Components/CAmbientSphereLight.h>
#include <WpCore/ECS/Components/CDirectionalLight.h>
#include <WpCore/ECS/Components/CReflectionProbe.h>
#include <WpCore/Rendering/SceneRenderer.h>
#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Panels/AssetView.h>
#include <WpEditor/Rendering/GridRenderPass.h>
#include <WpEditor/Rendering/DebugModelRenderFeature.h>
#include <WpRendering/Features/FrameInfoRenderFeature.h>
#include <WpTools/Utils/PathParser.h>
#include <WpUI/Plugins/DDTarget.h>

WpEditor::Panels::AssetView::AssetView
(
	const std::string& p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings
) : AViewControllable(p_title, p_opened, p_windowSettings)
{
	using namespace WpRendering::Features;
	using namespace WpEditor::Rendering;
	using namespace WpRendering::Settings;
	using enum WpRendering::Features::EFeatureExecutionPolicy;

	m_renderer = std::make_unique<WpCore::Rendering::SceneRenderer>(*EDITOR_CONTEXT(driver));

	m_renderer->AddFeature<DebugModelRenderFeature, NEVER>();
	m_renderer->AddFeature<DebugShapeRenderFeature, NEVER>();
	m_renderer->AddFeature<FrameInfoRenderFeature, ALWAYS>();

	m_renderer->AddPass<WpEditor::Rendering::GridRenderPass>("Grid", WpRendering::Settings::ERenderPassOrder::Debug);

	m_camera.SetFar(5000.0f);

	m_scene.AddDefaultLights();
	m_scene.AddDefaultPostProcessStack();
	m_scene.AddDefaultAtmosphere();
	m_scene.AddDefaultReflections();

	m_assetActor = &m_scene.CreateActor("Asset");
	m_modelRenderer = &m_assetActor->AddComponent<WpCore::ECS::Components::CModelRenderer>();
	m_modelRenderer->SetFrustumBehaviour(WpCore::ECS::Components::CModelRenderer::EFrustumBehaviour::DISABLED);
	m_materialRenderer = &m_assetActor->AddComponent<WpCore::ECS::Components::CMaterialRenderer>();
	m_materialRenderer->SetVisibilityFlags(WpCore::Rendering::EVisibilityFlags::GEOMETRY | WpCore::Rendering::EVisibilityFlags::SHADOW);

	m_cameraController.LockTargetActor(*m_assetActor);
	
	/* Default Material */
	m_defaultMaterial.SetShader(EDITOR_CONTEXT(shaderManager)[":Shaders\\Standard.wpfx"]);
	m_defaultMaterial.SetProperty("u_Metallic", 0.0f);
	m_defaultMaterial.SetProperty("u_Roughness", 0.5f);

	/* Texture Material */
	m_textureMaterial.SetShader(EDITOR_CONTEXT(shaderManager)[":Shaders\\Unlit.wpfx"]);
	m_textureMaterial.SetProperty("u_Diffuse", WpMaths::FVector4(1.f, 1.f, 1.f, 1.f));
	m_textureMaterial.SetBackfaceCulling(false);
	m_textureMaterial.SetBlendable(true);
	m_textureMaterial.SetProperty("u_DiffuseMap", static_cast<WpRendering::Resources::Texture*>(nullptr));

	m_image->AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, WpUI::Widgets::Layout::Group*>>>("File").DataReceivedEvent += [this](auto p_data)
	{
		std::string path = p_data.first;

		switch (WpTools::Utils::PathParser::GetFileType(path))
		{
		case WpTools::Utils::PathParser::EFileType::MODEL:
			if (auto resource = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ModelManager>().GetResource(path); resource)
				SetModel(*resource);
			break;
		case WpTools::Utils::PathParser::EFileType::TEXTURE:
			if (auto resource = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::TextureManager>().GetResource(path); resource)
				SetTexture(*resource);
			break;

		case WpTools::Utils::PathParser::EFileType::MATERIAL:
			if (auto resource = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::MaterialManager>().GetResource(path); resource)
				SetMaterial(*resource);
			break;

		default:
			break;
		}
	};
}

WpCore::SceneSystem::Scene* WpEditor::Panels::AssetView::GetScene()
{
	return &m_scene;
}

void WpEditor::Panels::AssetView::SetResource(ViewableResource p_resource)
{
	if (auto pval = std::get_if<WpRendering::Resources::Model*>(&p_resource); pval && *pval)
	{
		SetModel(**pval);
	}
	else if (auto pval = std::get_if<WpRendering::Resources::Texture*>(&p_resource); pval && *pval)
	{
		SetTexture(**pval);
	}
	else if (auto pval = std::get_if<WpCore::Resources::Material*>(&p_resource); pval && *pval)
	{
		SetMaterial(**pval);
	}
}

void WpEditor::Panels::AssetView::ClearResource()
{
	m_resource = static_cast<WpRendering::Resources::Texture*>(nullptr);
	m_modelRenderer->SetModel(nullptr);
}

void WpEditor::Panels::AssetView::SetTexture(WpRendering::Resources::Texture& p_texture)
{
	m_resource = &p_texture;
	m_assetActor->transform.SetLocalRotation(WpMaths::FQuaternion({ 90.0f, 0.0f, 0.0f }));
	m_assetActor->transform.SetLocalScale(WpMaths::FVector3::One * 3.0f);
	m_modelRenderer->SetModel(EDITOR_CONTEXT(editorResources)->GetModel("Plane"));
	m_textureMaterial.SetProperty("u_DiffuseMap", &p_texture);
	m_materialRenderer->FillWithMaterial(m_textureMaterial);

	m_cameraController.MoveToTarget(*m_assetActor);
}

void WpEditor::Panels::AssetView::SetModel(WpRendering::Resources::Model& p_model)
{
	m_resource = &p_model;
	m_assetActor->transform.SetLocalRotation(WpMaths::FQuaternion::Identity);
	m_assetActor->transform.SetLocalScale(WpMaths::FVector3::One);
	m_modelRenderer->SetModel(&p_model);
	m_materialRenderer->FillWithEmbeddedMaterials(true, &m_defaultMaterial);

	m_cameraController.MoveToTarget(*m_assetActor);
}

void WpEditor::Panels::AssetView::SetMaterial(WpCore::Resources::Material& p_material)
{
	m_resource = &p_material;
	m_assetActor->transform.SetLocalRotation(WpMaths::FQuaternion::Identity);
	m_assetActor->transform.SetLocalScale(WpMaths::FVector3::One);
	m_modelRenderer->SetModel(EDITOR_CONTEXT(editorResources)->GetModel("Sphere"));
	m_materialRenderer->FillWithMaterial(p_material);

	m_cameraController.MoveToTarget(*m_assetActor);
}

const WpEditor::Panels::AssetView::ViewableResource& WpEditor::Panels::AssetView::GetResource() const
{
	return m_resource;
}
