/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Entities/Camera.h>
#include <WpRendering/Features/DebugShapeRenderFeature.h>
#include <WpRendering/Core/CompositeRenderer.h>

#include <WpCore/ECS/Actor.h>
#include <WpCore/SceneSystem/SceneManager.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <WpCore/Resources/Material.h>
#include <WpCore/ECS/Components/CAmbientBoxLight.h>
#include <WpCore/ECS/Components/CAmbientSphereLight.h>

#include "WpEditor/Core/Context.h"

namespace WpEditor::Rendering
{
	/**
	* Draw the scene for actor picking
	*/
	class OutlineRenderFeature : public WpRendering::Features::ARenderFeature
	{
	public:
		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		*/
		OutlineRenderFeature(
			WpRendering::Core::CompositeRenderer& p_renderer,
			WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
		);

		/**
		* Draw an outline around the given actor
		* @param p_actor
		* @param p_color
		* @param p_thickness
		*/
		virtual void DrawOutline(WpCore::ECS::Actor& p_actor, const WpMaths::FVector4& p_color, float p_thickness);

	private:
		void DrawStencilPass(WpCore::ECS::Actor& p_actor);
		void DrawOutlinePass(WpCore::ECS::Actor& p_actor, const WpMaths::FVector4& p_color, float p_thickness);
		
		void DrawActorToStencil(WpRendering::Data::PipelineState p_pso, WpCore::ECS::Actor& p_actor);
		void DrawActorOutline(WpRendering::Data::PipelineState p_pso, WpCore::ECS::Actor& p_actor, const WpMaths::FVector4& p_color);
		void DrawModelToStencil(
			WpRendering::Data::PipelineState p_pso,
			const WpMaths::FMatrix4& p_worldMatrix,
			WpRendering::Resources::Model& p_model,
			WpTools::Utils::OptRef<const WpCore::ECS::Components::CMaterialRenderer::MaterialList> p_materials = std::nullopt,
			const WpCore::ECS::Components::CSkinnedMeshRenderer* p_skinnedRenderer = nullptr
		);
		void DrawModelOutline(
			WpRendering::Data::PipelineState p_pso,
			const WpMaths::FMatrix4& p_worldMatrix,
			WpRendering::Resources::Model& p_model,
			const WpMaths::FVector4& p_color,
			WpTools::Utils::OptRef<const WpCore::ECS::Components::CMaterialRenderer::MaterialList> p_materials = std::nullopt,
			const WpCore::ECS::Components::CSkinnedMeshRenderer* p_skinnedRenderer = nullptr
		);

	private:
		WpCore::Resources::Material m_stencilFillMaterial;
		WpCore::Resources::Material m_outlineMaterial;
	};
}
