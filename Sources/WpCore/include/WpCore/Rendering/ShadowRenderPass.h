/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Entities/Camera.h>
#include <WpRendering/Features/DebugShapeRenderFeature.h>

#include <WpCore/ECS/Actor.h>
#include <WpCore/SceneSystem/SceneManager.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/Resources/Material.h>
#include <WpCore/ECS/Components/CAmbientBoxLight.h>
#include <WpCore/ECS/Components/CAmbientSphereLight.h>
#include <WpCore/Rendering/SceneRenderer.h>

namespace WpCore::Rendering
{
	/**
	* Draw the scene to a depth buffer from the point of view of each light source
	*/
	class ShadowRenderPass : public WpRendering::Core::ARenderPass
	{
	public:
		/**
		* Constructor
		* @param p_renderer
		*/
		ShadowRenderPass(WpRendering::Core::CompositeRenderer& p_renderer);

	private:
		virtual void Draw(WpRendering::Data::PipelineState p_pso) override;

		void _DrawShadows(
			WpRendering::Data::PipelineState p_pso,
			WpCore::SceneSystem::Scene& p_scene
		);

	private:
		WpCore::Resources::Material m_shadowMaterial;
		bool m_warnedAboutExtraShadowCasters = false;
	};
}