/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Features/ARenderFeature.h>

namespace WpEditor::Rendering
{
	/**
	* Provide utility methods to draw a model quickly using a single material for all its submeshes
	*/
	class DebugModelRenderFeature : public WpRendering::Features::ARenderFeature
	{
	public:
		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		*/
		DebugModelRenderFeature(
			WpRendering::Core::CompositeRenderer& p_renderer,
			WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
		);

		/**
		* Utility function to draw a whole model with a single material,
		* instead of drawing sub-meshes with their individual materials
		* @param p_pso
		* @param p_model
		* @param p_material
		* @param p_modelMatrix
		*/
		virtual void DrawModelWithSingleMaterial(
			WpRendering::Data::PipelineState p_pso,
			WpRendering::Resources::Model& p_model,
			WpRendering::Data::Material& p_material,
			const WpMaths::FMatrix4& p_modelMatrix
		);
	};
}
