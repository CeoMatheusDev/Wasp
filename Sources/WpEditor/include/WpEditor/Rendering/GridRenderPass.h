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

#include "WpEditor/Core/Context.h"

namespace WpEditor::Rendering
{
	/**
	* Draw a grid
	*/
	class GridRenderPass : public WpRendering::Core::ARenderPass
	{
	public:
		struct GridDescriptor
		{
			WpMaths::FVector3 gridColor;
			WpMaths::FVector3 viewPosition;
		};

		/**
		* Constructor
		* @param p_renderer
		*/
		GridRenderPass(WpRendering::Core::CompositeRenderer& p_renderer);

	protected:
		virtual void Draw(WpRendering::Data::PipelineState p_pso) override;

	private:
		WpCore::Resources::Material m_gridMaterial;
	};
}