/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Components/CCamera.h>
#include <WpCore/ECS/Components/CDirectionalLight.h>
#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/ECS/Components/CCharacterController.h>
#include <WpCore/ECS/Components/CJoint.h>
#include <WpCore/ECS/Components/CPhysicalBox.h>
#include <WpCore/ECS/Components/CPhysicalConvex.h>
#include <WpCore/ECS/Components/CPhysicalMesh.h>
#include <WpCore/ECS/Components/CPhysicalCapsule.h>
#include <WpCore/ECS/Components/CPhysicalSphere.h>
#include <WpCore/ECS/Components/CPointLight.h>
#include <WpCore/ECS/Components/CSpotLight.h>
#include <WpCore/Rendering/EngineDrawableDescriptor.h>
#include <WpCore/Rendering/ReflectionRenderFeature.h>

#include <WpDebug/Assertion.h>

#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Core/EditorResources.h>
#include <WpEditor/Panels/AView.h>
#include <WpEditor/Panels/GameView.h>
#include <WpEditor/Rendering/DebugModelRenderFeature.h>
#include <WpEditor/Rendering/DebugSceneRenderer.h>
#include <WpEditor/Rendering/GizmoRenderFeature.h>
#include <WpEditor/Rendering/GridRenderPass.h>
#include <WpEditor/Rendering/OutlineRenderFeature.h>
#include <WpEditor/Rendering/PickingRenderPass.h>
#include <WpEditor/Settings/EditorSettings.h>

#include <WpRendering/Features/DebugShapeRenderFeature.h>
#include <WpRendering/Features/FrameInfoRenderFeature.h>
#include <WpRendering/Features/LightingRenderFeature.h>
#include <WpRendering/Utils/Profiling.h>

using namespace WpMaths;
using namespace WpRendering::Resources;
using namespace WpCore::Resources;

namespace
{
	const WpMaths::FVector3 kDebugBoundsColor = { 1.0f, 0.0f, 0.0f };
	const WpMaths::FVector3 kLightVolumeColor = { 1.0f, 1.0f, 0.0f };
	const WpMaths::FVector3 kColliderColor = { 0.0f, 1.0f, 0.0f };
	const WpMaths::FVector3 kFrustumColor = { 1.0f, 1.0f, 1.0f };

	const WpMaths::FVector4 kHoveredOutlineColor{ 1.0f, 1.0f, 0.0f, 1.0f };
	const WpMaths::FVector4 kSelectedOutlineColor{ 1.0f, 0.7f, 0.0f, 1.0f };

	constexpr float kHoveredOutlineWidth = 2.5f;
	constexpr float kSelectedOutlineWidth = 5.0f;

	WpMaths::FMatrix4 CalculateUnscaledModelMatrix(WpCore::ECS::Actor& p_actor)
	{
		auto translation = FMatrix4::Translation(p_actor.transform.GetWorldPosition());
		auto rotation = FQuaternion::ToMatrix4(p_actor.transform.GetWorldRotation());
		return translation * rotation;
	}

	std::optional<std::string> GetLightTypeTextureName(WpRendering::Settings::ELightType type)
	{
		using namespace WpRendering::Settings;

		switch (type)
		{
		case ELightType::POINT: return "Point_Light";
		case ELightType::SPOT: return "Spot_Light";
		case ELightType::DIRECTIONAL: return "Directional_Light";
		case ELightType::AMBIENT_BOX: return "Ambient_Box_Light";
		case ELightType::AMBIENT_SPHERE: return "Ambient_Sphere_Light";
		}

		return std::nullopt;
	}

	WpMaths::FMatrix4 CreateDebugDirectionalLight()
	{
		WpRendering::Entities::Light directionalLight{
			.intensity = 2.0f,
			.type = WpRendering::Settings::ELightType::DIRECTIONAL,
		};

		directionalLight.transform->SetLocalPosition({ 0.0f, 10.0f, 0.0f });
		directionalLight.transform->SetLocalRotation(WpMaths::FQuaternion({ 120.0f, -40.0f, 0.0f }));
		return directionalLight.GenerateMatrix();
	}

	WpMaths::FMatrix4 CreateDebugAmbientLight()
	{
		return WpRendering::Entities::Light{
			.intensity = 0.01f,
			.constant = 10000.0f, // radius
			.type = WpRendering::Settings::ELightType::AMBIENT_SPHERE
		}.GenerateMatrix();
	}

	std::unique_ptr<WpRendering::Graphics::Buffer> CreateDebugLightBuffer()
	{
		auto lightBuffer = std::make_unique<WpRendering::Graphics::Buffer>();

		const auto lightMatrices = std::to_array<WpMaths::FMatrix4>({
			CreateDebugDirectionalLight(),
			CreateDebugAmbientLight()
		});

		lightBuffer->Allocate(sizeof(lightMatrices), WpRendering::Types::EAccessSpecifier::STATIC_READ);
		lightBuffer->Upload(lightMatrices.data());

		return lightBuffer;
	}
}

class DebugCamerasRenderPass : public WpRendering::Core::ARenderPass
{
public:
	DebugCamerasRenderPass(WpRendering::Core::CompositeRenderer& p_renderer) : WpRendering::Core::ARenderPass(p_renderer)
	{
		m_fakeLightsBuffer = CreateDebugLightBuffer();

		m_cameraMaterial.SetShader(EDITOR_CONTEXT(shaderManager)[":Shaders\\Standard.wpfx"]);
		m_cameraMaterial.SetProperty("u_Albedo", FVector4{ 0.0f, 0.447f, 1.0f, 1.0f });
		m_cameraMaterial.SetProperty("u_Metallic", 0.0f);
		m_cameraMaterial.SetProperty("u_Roughness", 0.25f);
		m_cameraMaterial.SetProperty("u_BuiltInToneMapping", true);
		/* This pass runs after post-processing, on a display-referred buffer, so
		 * the material has to reach display values itself (ACES + gamma) */
		m_cameraMaterial.SetProperty("u_BuiltInGammaCorrection", true);
	}

protected:
	virtual void Draw(WpRendering::Data::PipelineState p_pso) override
	{
		ZoneScoped;
		TracyGpuZone("DebugCamerasRenderPass");

		using namespace WpRendering::Features;

		const auto lightingRenderFeature = WpTools::Utils::OptRef<LightingRenderFeature>{
			m_renderer.HasFeature<LightingRenderFeature>() ?
			m_renderer.GetFeature<LightingRenderFeature>() :
			WpTools::Utils::OptRef<LightingRenderFeature>{std::nullopt}
		};

		// Override the light buffer with fake lights
		m_fakeLightsBuffer->Bind(
			WpRendering::Types::EBufferType::SHADER_STORAGE,
			lightingRenderFeature ?
			lightingRenderFeature->GetBufferBindingPoint() :
			0
		);

		auto& sceneDescriptor = m_renderer.GetDescriptor<WpCore::Rendering::SceneRenderer::SceneDescriptor>();

		for (auto camera : sceneDescriptor.scene.GetFastAccessComponents().cameras)
		{
			auto& actor = camera->owner;

			if (actor.IsActive())
			{
				auto& model = *EDITOR_CONTEXT(editorResources)->GetModel("Camera");
				auto modelMatrix = CalculateUnscaledModelMatrix(actor);

				m_renderer.GetFeature<WpEditor::Rendering::DebugModelRenderFeature>()
					.DrawModelWithSingleMaterial(p_pso, model, m_cameraMaterial, modelMatrix);
			}
		}

		if (lightingRenderFeature)
		{
			// Bind back the original light buffer
			lightingRenderFeature->Bind();
		}
	}

private:
	WpCore::Resources::Material m_cameraMaterial;
	std::unique_ptr<WpRendering::Graphics::Buffer> m_fakeLightsBuffer;
};

class DebugReflectionProbesRenderPass : public WpRendering::Core::ARenderPass
{
public:
	DebugReflectionProbesRenderPass(WpRendering::Core::CompositeRenderer& p_renderer) : WpRendering::Core::ARenderPass(p_renderer)
	{
		m_fakeLightsBuffer = CreateDebugLightBuffer();

		m_reflectiveMaterial.SetDepthTest(false);
		m_reflectiveMaterial.SetShader(EDITOR_CONTEXT(shaderManager)[":Shaders\\Standard.wpfx"]);
		m_reflectiveMaterial.SetProperty("u_Albedo", FVector4{ 1.0, 1.0f, 1.0f, 1.0f });
		m_reflectiveMaterial.SetProperty("u_Metallic", 1.0f);
		m_reflectiveMaterial.SetProperty("u_Roughness", 0.0f);
		m_reflectiveMaterial.SetProperty("u_BuiltInToneMapping", true);
		/* This pass runs after post-processing, on a display-referred buffer, so
		 * the material has to reach display values itself (ACES + gamma) */
		m_reflectiveMaterial.SetProperty("u_BuiltInGammaCorrection", true);
	}

protected:
	virtual void Draw(WpRendering::Data::PipelineState p_pso) override
	{
		ZoneScoped;
		TracyGpuZone("DebugReflectionProbesRenderPass");

		using namespace WpRendering::Features;

		const auto lightingRenderFeature = WpTools::Utils::OptRef<LightingRenderFeature>{
			m_renderer.HasFeature<LightingRenderFeature>() ?
			m_renderer.GetFeature<LightingRenderFeature>() :
			WpTools::Utils::OptRef<LightingRenderFeature>{std::nullopt}
		};

		// Override the light buffer with fake lights
		m_fakeLightsBuffer->Bind(
			WpRendering::Types::EBufferType::SHADER_STORAGE,
			lightingRenderFeature ?
			lightingRenderFeature->GetBufferBindingPoint() :
			0
		);

		auto& sceneDescriptor = m_renderer.GetDescriptor<WpCore::Rendering::SceneRenderer::SceneDescriptor>();
		auto& reflectionRenderFeature = m_renderer.GetFeature<WpCore::Rendering::ReflectionRenderFeature>();

		for (auto reflectionProbe : sceneDescriptor.scene.GetFastAccessComponents().reflectionProbes)
		{
			auto& actor = reflectionProbe->owner;

			if (actor.IsActive())
			{
				auto& model = *EDITOR_CONTEXT(editorResources)->GetModel("Sphere");
				auto modelMatrix =
					WpMaths::FMatrix4::Scale(
						WpMaths::FMatrix4::Translate(
							CalculateUnscaledModelMatrix(actor),
							reflectionProbe->GetCapturePosition()
						),
						WpMaths::FVector3::One * WpEditor::Settings::EditorSettings::ReflectionProbeScale
					);

				reflectionRenderFeature.PrepareProbe(*reflectionProbe);
				reflectionRenderFeature.SendProbeData(m_reflectiveMaterial, *reflectionProbe);
				reflectionRenderFeature.BindProbe(*reflectionProbe);

				m_renderer.GetFeature<WpEditor::Rendering::DebugModelRenderFeature>()
					.DrawModelWithSingleMaterial(p_pso, model, m_reflectiveMaterial, modelMatrix);
			}
		}

		if (lightingRenderFeature)
		{
			// Bind back the original light buffer
			lightingRenderFeature->Bind();
		}
	}

private:
	WpCore::Resources::Material m_reflectiveMaterial;
	std::unique_ptr<WpRendering::Graphics::Buffer> m_fakeLightsBuffer;
};

class DebugLightsRenderPass : public WpRendering::Core::ARenderPass
{
public:
	DebugLightsRenderPass(WpRendering::Core::CompositeRenderer& p_renderer) : WpRendering::Core::ARenderPass(p_renderer)
	{
		m_lightMaterial.SetShader(EDITOR_CONTEXT(editorResources)->GetShader("Billboard"));
		m_lightMaterial.SetProperty("u_Diffuse", FVector4{ 1.f, 1.f, 0.5f, 0.5f });
		m_lightMaterial.SetBackfaceCulling(false);
		m_lightMaterial.SetBlendable(true);
		m_lightMaterial.SetDepthTest(false);
	}

protected:
	virtual void Draw(WpRendering::Data::PipelineState p_pso) override
	{
		ZoneScoped;
		TracyGpuZone("DebugLightsRenderPass");

		auto& sceneDescriptor = m_renderer.GetDescriptor<WpCore::Rendering::SceneRenderer::SceneDescriptor>();

		m_lightMaterial.SetProperty("u_Scale", WpEditor::Settings::EditorSettings::LightBillboardScale * 0.1f);

		for (auto light : sceneDescriptor.scene.GetFastAccessComponents().lights)
		{
			auto& actor = light->owner;

			if (actor.IsActive())
			{
				auto& model = *EDITOR_CONTEXT(editorResources)->GetModel("Vertical_Plane");
				auto modelMatrix = WpMaths::FMatrix4::Translation(actor.transform.GetWorldPosition());

				auto lightTypeTextureName = GetLightTypeTextureName(light->GetData().type);

				auto lightTexture =
					lightTypeTextureName ?
					EDITOR_CONTEXT(editorResources)->GetTexture(lightTypeTextureName.value()) :
					nullptr;

				const auto& lightColor = light->GetColor();
				m_lightMaterial.SetProperty("u_DiffuseMap", lightTexture);
				m_lightMaterial.SetProperty("u_Diffuse", WpMaths::FVector4(lightColor.x, lightColor.y, lightColor.z, 0.75f));

				m_renderer.GetFeature<WpEditor::Rendering::DebugModelRenderFeature>()
					.DrawModelWithSingleMaterial(p_pso, model, m_lightMaterial, modelMatrix);
			}
		}
	}

private:
	WpCore::Resources::Material m_lightMaterial;
};

class DebugActorRenderPass : public WpRendering::Core::ARenderPass
{
public:
	DebugActorRenderPass(WpRendering::Core::CompositeRenderer& p_renderer) : WpRendering::Core::ARenderPass(p_renderer),
		m_debugShapeFeature(m_renderer.GetFeature<WpRendering::Features::DebugShapeRenderFeature>())
	{
		
	}

protected:
	WpRendering::Features::DebugShapeRenderFeature& m_debugShapeFeature;

	virtual void Draw(WpRendering::Data::PipelineState p_pso) override
	{
		ZoneScoped;
		TracyGpuZone("DebugActorRenderPass");

		// Clear stencil buffer for outline rendering
		m_renderer.Clear(false, false, true);

		auto& debugSceneDescriptor = m_renderer.GetDescriptor<WpEditor::Rendering::DebugSceneRenderer::DebugSceneDescriptor>();

		if (debugSceneDescriptor.selectedActor)
		{
			auto& selectedActor = debugSceneDescriptor.selectedActor.value();
			const bool isActorHovered = debugSceneDescriptor.highlightedActor && debugSceneDescriptor.highlightedActor->GetID() == selectedActor.GetID();

			DrawActorDebugElements(selectedActor);
			m_renderer.GetFeature<WpEditor::Rendering::OutlineRenderFeature>().DrawOutline(
				selectedActor,
				isActorHovered ?
				kHoveredOutlineColor :
				kSelectedOutlineColor,
				kSelectedOutlineWidth
			);
			m_renderer.Clear(false, true, false, WpMaths::FVector3::Zero);
			m_renderer.GetFeature<WpEditor::Rendering::GizmoRenderFeature>().DrawGizmo(
				selectedActor.transform.GetWorldPosition(),
				selectedActor.transform.GetWorldRotation(),
				debugSceneDescriptor.gizmoOperation,
				false,
				debugSceneDescriptor.highlightedGizmoDirection
			);
		}
		
		if (debugSceneDescriptor.highlightedActor)
		{
			auto& highlightedActor = debugSceneDescriptor.highlightedActor.value();

			// Render the outline only if the actor is not already selected (as its outline render should have been handled already).
			if (!debugSceneDescriptor.selectedActor || highlightedActor.GetID() != debugSceneDescriptor.selectedActor->GetID())
			{
				m_renderer.GetFeature<WpEditor::Rendering::OutlineRenderFeature>().DrawOutline(highlightedActor, kHoveredOutlineColor, kHoveredOutlineWidth);
			}
		}
	}

	void DrawActorDebugElements(WpCore::ECS::Actor& p_actor)
	{
		if (p_actor.IsActive())
		{
			/* Render static mesh outline and bounding spheres */
			if (WpEditor::Settings::EditorSettings::ShowGeometryBounds)
			{
				auto modelRenderer = p_actor.GetComponent<WpCore::ECS::Components::CModelRenderer>();

				if (modelRenderer && modelRenderer->GetModel())
				{
					DrawBoundingSpheres(*modelRenderer);
				}
			}

			/* Render camera component frustum */
			if (auto cameraComponent = p_actor.GetComponent<WpCore::ECS::Components::CCamera>(); cameraComponent)
			{
				DrawCameraFrustum(*cameraComponent);
			}

			/* Render camera component frustum */
			if (auto reflectionProbeComponent = p_actor.GetComponent<WpCore::ECS::Components::CReflectionProbe>(); reflectionProbeComponent)
			{
				if (reflectionProbeComponent->GetInfluencePolicy() == WpCore::ECS::Components::CReflectionProbe::EInfluencePolicy::LOCAL)
				{
					DrawReflectionProbeInfluenceVolume(*reflectionProbeComponent);
				}
			}

			/* Render the actor collider */
			if (p_actor.GetComponent<WpCore::ECS::Components::CPhysicalObject>() ||
				p_actor.GetComponent<WpCore::ECS::Components::CCharacterController>())
			{
				DrawActorCollider(p_actor);
			}

			/* Render the actor joints */
			if (auto jointComponent = p_actor.GetComponent<WpCore::ECS::Components::CJoint>(); jointComponent)
			{
				DrawActorJoint(*jointComponent);
			}

			/* Render the actor ambient light */
			if (auto ambientBoxComp = p_actor.GetComponent<WpCore::ECS::Components::CAmbientBoxLight>())
			{
				DrawAmbientBoxVolume(*ambientBoxComp);
			}

			if (auto ambientSphereComp = p_actor.GetComponent<WpCore::ECS::Components::CAmbientSphereLight>())
			{
				DrawAmbientSphereVolume(*ambientSphereComp);
			}

			if (WpEditor::Settings::EditorSettings::ShowLightBounds)
			{
				if (auto light = p_actor.GetComponent<WpCore::ECS::Components::CLight>())
				{
					DrawLightBounds(*light);
				}
			}

			for (auto& child : p_actor.GetChildren())
			{
				DrawActorDebugElements(*child);
			}
		}
	}

	void DrawFrustumLines(
		const WpMaths::FVector3& pos,
		const WpMaths::FVector3& forward,
		float near,
		const float far,
		const WpMaths::FVector3& a,
		const WpMaths::FVector3& b,
		const WpMaths::FVector3& c,
		const WpMaths::FVector3& d,
		const WpMaths::FVector3& e,
		const WpMaths::FVector3& f,
		const WpMaths::FVector3& g,
		const WpMaths::FVector3& h
	)
	{
		auto pso = m_renderer.CreatePipelineState();

		// Convenient lambda to draw a frustum line
		auto draw = [&](const FVector3& p_start, const FVector3& p_end, const float planeDistance) {
			auto offset = pos + forward * planeDistance;
			auto start = offset + p_start;
			auto end = offset + p_end;
			m_debugShapeFeature.DrawLine(pso, start, end, kFrustumColor, 1.0f, false);
		};

		// Draw near plane
		draw(a, b, near);
		draw(b, d, near);
		draw(d, c, near);
		draw(c, a, near);

		// Draw far plane
		draw(e, f, far);
		draw(f, h, far);
		draw(h, g, far);
		draw(g, e, far);

		// Draw lines between near and far planes
		draw(a + forward * near, e + forward * far, 0);
		draw(b + forward * near, f + forward * far, 0);
		draw(c + forward * near, g + forward * far, 0);
		draw(d + forward * near, h + forward * far, 0);
	}

	void DrawCameraPerspectiveFrustum(std::pair<uint16_t, uint16_t>& p_size, WpCore::ECS::Components::CCamera& p_camera)
	{
		const auto& owner = p_camera.owner;
		auto& camera = p_camera.GetCamera();

		const auto& cameraPos = owner.transform.GetWorldPosition();
		const auto& cameraRotation = owner.transform.GetWorldRotation();
		const auto& cameraForward = owner.transform.GetWorldForward();

		camera.CacheMatrices(p_size.first, p_size.second); // TODO: We shouldn't cache matrices mid air, we could use another function to get the matrices/calculate
		const auto proj = FMatrix4::Transpose(camera.GetProjectionMatrix());
		const auto near = camera.GetNear();
		const auto far = camera.GetFar();

		const auto nLeft = near * (proj.data[2] - 1.0f) / proj.data[0];
		const auto nRight = near * (1.0f + proj.data[2]) / proj.data[0];
		const auto nTop = near * (1.0f + proj.data[6]) / proj.data[5];
		const auto nBottom = near * (proj.data[6] - 1.0f) / proj.data[5];

		const auto fLeft = far * (proj.data[2] - 1.0f) / proj.data[0];
		const auto fRight = far * (1.0f + proj.data[2]) / proj.data[0];
		const auto fTop = far * (1.0f + proj.data[6]) / proj.data[5];
		const auto fBottom = far * (proj.data[6] - 1.0f) / proj.data[5];

		auto a = cameraRotation * FVector3{ nLeft, nTop, 0 };
		auto b = cameraRotation * FVector3{ nRight, nTop, 0 };
		auto c = cameraRotation * FVector3{ nLeft, nBottom, 0 };
		auto d = cameraRotation * FVector3{ nRight, nBottom, 0 };
		auto e = cameraRotation * FVector3{ fLeft, fTop, 0 };
		auto f = cameraRotation * FVector3{ fRight, fTop, 0 };
		auto g = cameraRotation * FVector3{ fLeft, fBottom, 0 };
		auto h = cameraRotation * FVector3{ fRight, fBottom, 0 };

		DrawFrustumLines(cameraPos, cameraForward, near, far, a, b, c, d, e, f, g, h);
	}

	void DrawCameraOrthographicFrustum(std::pair<uint16_t, uint16_t>& p_size, WpCore::ECS::Components::CCamera& p_camera)
	{
		auto& owner = p_camera.owner;
		auto& camera = p_camera.GetCamera();
		const auto ratio = p_size.first / static_cast<float>(p_size.second);

		const auto& cameraPos = owner.transform.GetWorldPosition();
		const auto& cameraRotation = owner.transform.GetWorldRotation();
		const auto& cameraForward = owner.transform.GetWorldForward();

		const auto near = camera.GetNear();
		const auto far = camera.GetFar();
		const auto size = p_camera.GetSize();

		const auto right = ratio * size;
		const auto left = -right;
		const auto top = size;
		const auto bottom = -top;

		const auto a = cameraRotation * FVector3{ left, top, 0 };
		const auto b = cameraRotation * FVector3{ right, top, 0 };
		const auto c = cameraRotation * FVector3{ left, bottom, 0 };
		const auto d = cameraRotation * FVector3{ right, bottom, 0 };

		DrawFrustumLines(cameraPos, cameraForward, near, far, a, b, c, d, a, b, c, d);
	}

	void DrawCameraFrustum(WpCore::ECS::Components::CCamera& p_camera)
	{
		auto& gameView = EDITOR_PANEL(WpEditor::Panels::GameView, "Game View");
		auto gameViewSize = gameView.GetSafeSize();

		if (gameViewSize.first == 0 || gameViewSize.second == 0)
		{
			gameViewSize = { 16, 9 };
		}

		switch (p_camera.GetProjectionMode())
		{
		case WpRendering::Settings::EProjectionMode::ORTHOGRAPHIC:
			DrawCameraOrthographicFrustum(gameViewSize, p_camera);
			break;

		case WpRendering::Settings::EProjectionMode::PERSPECTIVE:
			DrawCameraPerspectiveFrustum(gameViewSize, p_camera);
			break;
		}
	}

	void DrawReflectionProbeInfluenceVolume(WpCore::ECS::Components::CReflectionProbe& p_reflectionProbe)
	{
		auto pso = m_renderer.CreatePipelineState();
		pso.depthTest = false;
		const auto& size = p_reflectionProbe.GetInfluenceSize();
		const auto position = p_reflectionProbe.owner.transform.GetWorldPosition();
		m_debugShapeFeature.DrawBox(
			pso,
			position,
			p_reflectionProbe.owner.transform.GetWorldRotation(),
			size,
			kDebugBoundsColor,
			1.0f,
			false
		);
	}

	/* Above this amount of triangles, drawing every edge of the collider costs too much
	 * for a debug overlay, so the wireframe is skipped */
	static constexpr std::uint32_t kMaxWireframeTriangles = 5000;

	void DrawMeshColliderWireframe(WpCore::ECS::Components::CPhysicalMeshCollider& p_collider, WpCore::ECS::Actor& p_actor)
	{
		/* Cooking is lazy, make sure the collider is up to date when inspected in the editor */
		p_collider.UpdateCollisionMesh();

		const auto& vertices = p_collider.GetWireframeVertices();

		if (!p_collider.HasCollisionMesh() || vertices.size() < 3 || p_collider.GetTriangleCount() > kMaxWireframeTriangles)
			return;

		auto pso = m_renderer.CreatePipelineState();
		pso.depthTest = false;

		const WpMaths::FVector3 worldPosition = p_actor.transform.GetWorldPosition();
		const WpMaths::FQuaternion worldRotation = p_actor.transform.GetWorldRotation();
		const WpMaths::FVector3 worldScale = p_actor.transform.GetWorldScale();

		auto toWorld = [&](const WpMaths::FVector3& p_vertex)
		{
			return worldPosition + worldRotation * (p_vertex * worldScale);
		};

		for (std::size_t i = 0; i + 2 < vertices.size(); i += 3)
		{
			const WpMaths::FVector3 a = toWorld(vertices[i]);
			const WpMaths::FVector3 b = toWorld(vertices[i + 1]);
			const WpMaths::FVector3 c = toWorld(vertices[i + 2]);

			m_debugShapeFeature.DrawLine(pso, a, b, WpMaths::FVector3{ 0.f, 1.f, 0.f }, 1.0f, false);
			m_debugShapeFeature.DrawLine(pso, b, c, WpMaths::FVector3{ 0.f, 1.f, 0.f }, 1.0f, false);
			m_debugShapeFeature.DrawLine(pso, c, a, WpMaths::FVector3{ 0.f, 1.f, 0.f }, 1.0f, false);
		}
	}

	void DrawActorCollider(WpCore::ECS::Actor& p_actor)
	{
		using namespace WpCore::ECS::Components;
		using namespace WpPhysics::Entities;

		auto pso = m_renderer.CreatePipelineState();
		pso.depthTest = false;

		/* Draw the box collider if any */
		if (auto boxColliderComponent = p_actor.GetComponent<WpCore::ECS::Components::CPhysicalBox>(); boxColliderComponent)
		{
			m_debugShapeFeature.DrawBox(
				pso,
				p_actor.transform.GetWorldPosition(),
				p_actor.transform.GetWorldRotation(),
				boxColliderComponent->GetSize() * p_actor.transform.GetWorldScale(),
				WpMaths::FVector3{ 0.f, 1.f, 0.f },
				1.0f,
				false
			);
		}

		/* Draw the sphere collider if any */
		if (auto sphereColliderComponent = p_actor.GetComponent<WpCore::ECS::Components::CPhysicalSphere>(); sphereColliderComponent)
		{
			FVector3 actorScale = p_actor.transform.GetWorldScale();
			float radius = sphereColliderComponent->GetRadius() * std::max(std::max(std::max(actorScale.x, actorScale.y), actorScale.z), 0.0f);

			m_debugShapeFeature.DrawSphere(
				pso,
				p_actor.transform.GetWorldPosition(),
				p_actor.transform.GetWorldRotation(),
				radius,
				WpMaths::FVector3{ 0.f, 1.f, 0.f },
				1.0f,
				false
			);
		}

		/* Draw the mesh and convex colliders if any (As a triangle wireframe) */
		if (auto meshColliderComponent = p_actor.GetComponent<WpCore::ECS::Components::CPhysicalMesh>(); meshColliderComponent)
			DrawMeshColliderWireframe(*meshColliderComponent, p_actor);

		if (auto convexColliderComponent = p_actor.GetComponent<WpCore::ECS::Components::CPhysicalConvex>(); convexColliderComponent)
			DrawMeshColliderWireframe(*convexColliderComponent, p_actor);

		/* Draw the character controller if any (At the position of the controller) */
		if (auto characterController = p_actor.GetComponent<WpCore::ECS::Components::CCharacterController>(); characterController)
		{
			m_debugShapeFeature.DrawCapsule(
				pso,
				characterController->GetPosition(),
				p_actor.transform.GetWorldRotation(),
				characterController->GetRadius(),
				characterController->GetHeight(),
				WpMaths::FVector3{ 0.f, 1.f, 1.f },
				1.0f,
				false
			);
		}

		/* Draw the capsule collider if any */
		if (auto capsuleColliderComponent = p_actor.GetComponent<WpCore::ECS::Components::CPhysicalCapsule>(); capsuleColliderComponent)
		{
			FVector3 actorScale = p_actor.transform.GetWorldScale();
			float radius = std::abs(capsuleColliderComponent->GetRadius() * std::max(std::max(actorScale.x, actorScale.z), 0.f));
			float height = std::abs(capsuleColliderComponent->GetHeight() * actorScale.y);

			m_debugShapeFeature.DrawCapsule(
				pso,
				p_actor.transform.GetWorldPosition(),
				p_actor.transform.GetWorldRotation(),
				radius,
				height,
				WpMaths::FVector3{ 0.f, 1.f, 0.f },
				1.0f,
				false
			);
		}

		/* Draw the additional shapes of a compound collider (In a distinct color) */
		if (auto physicalObject = p_actor.GetComponent<WpCore::ECS::Components::CPhysicalObject>(); physicalObject)
		{
			const WpMaths::FVector3 actorPosition = p_actor.transform.GetWorldPosition();
			const WpMaths::FQuaternion actorRotation = p_actor.transform.GetWorldRotation();
			const WpMaths::FVector3 actorScale = p_actor.transform.GetWorldScale();
			const WpMaths::FVector3 compoundColor{ 1.f, 0.5f, 0.f };

			for (const std::uint32_t shapeId : physicalObject->GetShapeIds())
			{
				const WpPhysics::Settings::ShapeSettings* shapeSettings = physicalObject->GetShape(shapeId);

				if (!shapeSettings)
					continue;

				/* The local pose of a shape is expressed in the space of its owner, and scaled with it */
				const WpMaths::FVector3 shapePosition = actorPosition + actorRotation * (shapeSettings->position * actorScale);
				const WpMaths::FQuaternion shapeRotation = actorRotation * shapeSettings->rotation;

				switch (shapeSettings->type)
				{
				case WpPhysics::Settings::EShapeType::BOX:
					m_debugShapeFeature.DrawBox(pso, shapePosition, shapeRotation, shapeSettings->size * actorScale, compoundColor, 1.0f, false);
					break;

				case WpPhysics::Settings::EShapeType::SPHERE:
				{
					const float radiusScale = std::max(std::max(actorScale.x, actorScale.y), actorScale.z);
					m_debugShapeFeature.DrawSphere(pso, shapePosition, shapeRotation, shapeSettings->radius * radiusScale, compoundColor, 1.0f, false);
					break;
				}

				case WpPhysics::Settings::EShapeType::CAPSULE:
					m_debugShapeFeature.DrawCapsule(
						pso,
						shapePosition,
						shapeRotation,
						shapeSettings->radius * std::max(actorScale.x, actorScale.z),
						shapeSettings->height * actorScale.y,
						compoundColor,
						1.0f,
						false
					);
					break;
				}
			}
		}
	}

	void DrawActorJoint(WpCore::ECS::Components::CJoint& p_joint)
	{
		auto pso = m_renderer.CreatePipelineState();
		pso.depthTest = false;

		const WpMaths::FVector3 anchor = p_joint.GetWorldAnchor();
		const WpMaths::FVector3 connectedAnchor = p_joint.GetConnectedWorldAnchor();
		const WpMaths::FVector3 color{ 1.f, 0.5f, 0.f };

		m_debugShapeFeature.DrawSphere(pso, anchor, WpMaths::FQuaternion::Identity, 0.15f, color, 1.0f, false);

		if (p_joint.IsConnected())
		{
			m_debugShapeFeature.DrawLine(pso, anchor, connectedAnchor, color, 1.0f, false);
			m_debugShapeFeature.DrawSphere(pso, connectedAnchor, WpMaths::FQuaternion::Identity, 0.15f, color, 1.0f, false);
		}
	}

	void DrawLightBounds(WpCore::ECS::Components::CLight& p_light)
	{
		auto pso = m_renderer.CreatePipelineState();
		pso.depthTest = false;

		auto& data = p_light.GetData();

		m_debugShapeFeature.DrawSphere(
			pso,
			data.transform->GetWorldPosition(),
			data.transform->GetWorldRotation(),
			data.CalculateEffectRange(),
			kDebugBoundsColor,
			1.0f,
			false
		);
	}

	void DrawAmbientBoxVolume(WpCore::ECS::Components::CAmbientBoxLight& p_ambientBoxLight)
	{
		auto pso = m_renderer.CreatePipelineState();
		pso.depthTest = false;

		auto& data = p_ambientBoxLight.GetData();

		m_debugShapeFeature.DrawBox(
			pso,
			p_ambientBoxLight.owner.transform.GetWorldPosition(),
			data.transform->GetWorldRotation(),
			{ data.constant, data.linear, data.quadratic },
			data.CalculateEffectRange(),
			1.0f,
			false
		);
	}

	void DrawAmbientSphereVolume(WpCore::ECS::Components::CAmbientSphereLight& p_ambientSphereLight)
	{
		auto pso = m_renderer.CreatePipelineState();
		pso.depthTest = false;

		auto& data = p_ambientSphereLight.GetData();

		m_debugShapeFeature.DrawSphere(
			pso,
			p_ambientSphereLight.owner.transform.GetWorldPosition(),
			p_ambientSphereLight.owner.transform.GetWorldRotation(),
			data.constant,
			kLightVolumeColor,
			1.0f,
			false
		);
	}

	void DrawBoundingSpheres(WpCore::ECS::Components::CModelRenderer& p_modelRenderer)
	{
		using namespace WpCore::ECS::Components;
		using namespace WpPhysics::Entities;
		using enum WpCore::ECS::Components::CModelRenderer::EFrustumBehaviour;

		auto pso = m_renderer.CreatePipelineState();

		const auto frustumBehaviour = p_modelRenderer.GetFrustumBehaviour();
		
		if (frustumBehaviour == DISABLED)
		{
			return; // No bounds to draw
		}

		// Draw the mesh, model, or custom bounding sphere
		if (auto model = p_modelRenderer.GetModel())
		{
			auto& actor = p_modelRenderer.owner;

			const auto& actorScale = actor.transform.GetWorldScale();
			const auto& actorRotation = actor.transform.GetWorldRotation();
			const auto& actorPosition = actor.transform.GetWorldPosition();

			float radiusScale = std::max(std::max(std::max(actorScale.x, actorScale.y), actorScale.z), 0.0f);

			const auto skinnedMeshRenderer = actor.GetComponent<CSkinnedMeshRenderer>();
			if (skinnedMeshRenderer && skinnedMeshRenderer->HasSkinningData())
			{
				radiusScale *= skinnedMeshRenderer->GetMeshBoundsScale();
			}

			auto drawBounds = [&](const WpRendering::Geometry::BoundingSphere& p_bounds) {
				const float scaledRadius = p_bounds.radius * radiusScale;
				const auto sphereOffset = WpMaths::FQuaternion::RotatePoint(
					p_bounds.position,
					actorRotation
				) * radiusScale;

				m_debugShapeFeature.DrawSphere(
					pso,
					actorPosition + sphereOffset,
					actorRotation,
					scaledRadius,
					kDebugBoundsColor,
					1.0f,
					false
				);
			};

			if (frustumBehaviour == MESH_BOUNDS)
			{
				for (auto mesh : model->GetMeshes())
				{
					drawBounds(mesh->GetBoundingSphere());
				}
			}
			else
			{
				drawBounds(
					frustumBehaviour == CUSTOM_BOUNDS ?
					p_modelRenderer.GetCustomBoundingSphere() :
					model->GetBoundingSphere()
				);
			}
		}
	}
};

WpEditor::Rendering::DebugSceneRenderer::DebugSceneRenderer(WpRendering::Context::Driver& p_driver) :
	WpCore::Rendering::SceneRenderer(p_driver, true /* enable stencil write, required by the grid */)
{
	using namespace WpRendering::Features;
	using namespace WpEditor::Rendering;
	using namespace WpRendering::Settings;
	using enum WpRendering::Features::EFeatureExecutionPolicy;

	AddFeature<FrameInfoRenderFeature, ALWAYS>();
	AddFeature<DebugShapeRenderFeature, FRAME_EVENTS_ONLY>();
	AddFeature<DebugModelRenderFeature, NEVER>();
	AddFeature<OutlineRenderFeature, NEVER>();
	AddFeature<GizmoRenderFeature, NEVER>();

	AddPass<GridRenderPass>("Grid", ERenderPassOrder::Debug);
	AddPass<DebugCamerasRenderPass>("Debug Cameras", ERenderPassOrder::Debug);
	AddPass<DebugReflectionProbesRenderPass>("Debug Reflection Probes", ERenderPassOrder::Debug);
	AddPass<DebugLightsRenderPass>("Debug Lights", ERenderPassOrder::Debug);
	AddPass<DebugActorRenderPass>("Debug Actor", ERenderPassOrder::Debug);
	AddPass<PickingRenderPass>("Picking", ERenderPassOrder::Debug);
}
