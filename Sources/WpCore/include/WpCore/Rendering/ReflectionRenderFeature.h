/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/ECS/Components/CReflectionProbe.h>
#include <WpCore/Rendering/SceneRenderer.h>
#include <WpCore/Resources/Material.h>
#include <WpCore/SceneSystem/SceneManager.h>

#include <WpRendering/Entities/Camera.h>
#include <WpRendering/Features/DebugShapeRenderFeature.h>

namespace WpCore::Rendering
{
	/**
	* Ensures that reflection probes data is provided to
	* the appropriate drawable entities.
	*/
	class ReflectionRenderFeature : public WpRendering::Features::ARenderFeature
	{
	public:
		/**
		* Provided by the scene renderer, this descriptor contains
		* reflection probes to evaluate and provide to the drawables.
		*/
		struct ReflectionDescriptor
		{
			std::vector<std::reference_wrapper<ECS::Components::CReflectionProbe>> reflectionProbes;
		};

		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		*/
		ReflectionRenderFeature(
			WpRendering::Core::CompositeRenderer& p_renderer,
			WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
		);

		/**
		* Prepare a given reflection probe for rendering.
		* @param p_reflectionProbe
		*/
		void PrepareProbe(WpCore::ECS::Components::CReflectionProbe& p_reflectionProbe);

		/**
		* Sends the reflection probe data to the material.
		* @param p_material
		* @param p_reflectionProbe (if set to nullopt, empty probe data will be sent)
		*/
		void SendProbeData(
			WpRendering::Data::Material& p_material,
			WpTools::Utils::OptRef<const WpCore::ECS::Components::CReflectionProbe> p_reflectionProbe
		);

		/**
		* Bind the reflection probe data to the proper binding point.
		* @param p_reflectionProbe
		* @param p_material
		*/
		void BindProbe(
			const WpCore::ECS::Components::CReflectionProbe& p_reflectionProbe
		);

	protected:
		virtual void OnBeginFrame(const WpRendering::Data::FrameDescriptor& p_frameDescriptor) override;
		virtual void OnBeforeDraw(WpRendering::Data::PipelineState& p_pso, const WpRendering::Entities::Drawable& p_drawable) override;
	};
}
