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
	* Ensures drawable are properly setup to receive shadows by
	* providing them with the shadow map and light-space matrix.
	*/
	class ShadowRenderFeature : public WpRendering::Features::ARenderFeature
	{
	public:
		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		*/
		ShadowRenderFeature(
			WpRendering::Core::CompositeRenderer& p_renderer,
			WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
		);

	protected:
		virtual void OnBeforeDraw(WpRendering::Data::PipelineState& p_pso, const WpRendering::Entities::Drawable& p_drawable);
	};
}