/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CAmbientBoxLight.h>
#include <WpCore/ECS/Components/CAmbientSphereLight.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/Resources/Material.h>
#include <WpCore/Rendering/SceneRenderer.h>
#include <WpCore/SceneSystem/SceneManager.h>

#include <WpEditor/Core/Context.h>
#include <WpEditor/Core/GizmoBehaviour.h>

#include <WpRendering/Entities/Camera.h>
#include <WpRendering/Features/DebugShapeRenderFeature.h>

namespace WpEditor::Rendering
{
	/**
	* Draw the scene for actor picking
	*/
	class PickingRenderPass : public WpRendering::Core::ARenderPass
	{
	public:
		using PickingResult =
			std::optional<
			std::variant<WpTools::Utils::OptRef<WpCore::ECS::Actor>,
			WpEditor::Core::GizmoBehaviour::EDirection>
		>;

		/**
		* Constructor
		* @param p_renderer
		*/
		PickingRenderPass(WpRendering::Core::CompositeRenderer& p_renderer);

		/**
		* Return the picking result at the given position
		* @param p_scene
		* @param p_x
		* @param p_y
		*/
		PickingResult ReadbackPickingResult(
			const WpCore::SceneSystem::Scene& p_scene,
			uint32_t p_x,
			uint32_t p_y
		);

	private:
		virtual void Draw(WpRendering::Data::PipelineState p_pso) override;
		void DrawPickableModels(WpRendering::Data::PipelineState p_pso, WpCore::SceneSystem::Scene& p_scene);
		void DrawPickableCameras(WpRendering::Data::PipelineState p_pso, WpCore::SceneSystem::Scene& p_scene);
		void DrawPickableReflectionProbes(WpRendering::Data::PipelineState p_pso, WpCore::SceneSystem::Scene& p_scene);
		void DrawPickableLights(WpRendering::Data::PipelineState p_pso, WpCore::SceneSystem::Scene& p_scene);
		void DrawPickableGizmo(
			WpRendering::Data::PipelineState p_pso,
			const WpMaths::FVector3& p_position,
			const WpMaths::FQuaternion& p_rotation,
			WpEditor::Core::EGizmoOperation p_operation
		);

	private:
		WpRendering::Graphics::Framebuffer m_actorPickingFramebuffer;
		WpCore::Resources::Material m_actorPickingFallbackMaterial;
		WpCore::Resources::Material m_reflectionProbeMaterial;
		WpCore::Resources::Material m_lightMaterial;
		WpCore::Resources::Material m_gizmoPickingMaterial;
	};
}
