/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include "WpRendering/Features/ARenderFeature.h"

namespace WpRendering::Features
{
	/**
	* The ShapeDrawer handles the drawing of basic shapes
	*/
	class DebugShapeRenderFeature : public ARenderFeature
	{
	public:
		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		*/
		DebugShapeRenderFeature(
			Core::CompositeRenderer& p_renderer,
			EFeatureExecutionPolicy p_executionPolicy
		);

		/**
		* Destructor
		*/
		virtual ~DebugShapeRenderFeature();

		/**
		* Draw a line in world space
		* @param p_pso
		* @param p_start
		* @param p_end
		* @param p_color
		* @param p_lineWidth
		*/
		void DrawLine(
			WpRendering::Data::PipelineState p_pso,
			const WpMaths::FVector3& p_start,
			const WpMaths::FVector3& p_end,
			const WpMaths::FVector3& p_color,
			float p_lineWidth = 1.0f,
			bool p_depthTest = true
		);

		/**
		* Draw a box in world space
		* @param p_pso
		* @param p_position
		* @param p_rotation
		* @param p_size
		* @param p_color
		* @param p_lineWidth
		*/
		void DrawBox(
			WpRendering::Data::PipelineState p_pso,
			const WpMaths::FVector3& p_position,
			const WpMaths::FQuaternion& p_rotation,
			const WpMaths::FVector3& p_size,
			const WpMaths::FVector3& p_color,
			float p_lineWidth = 1.0f,
			bool p_depthTest = true
		);

		/**
		* Draw a sphere in world space
		* @param p_pso
		* @param p_position
		* @param p_rotation
		* @param p_radius
		* @param p_color
		* @param p_lineWidth
		*/
		void DrawSphere(
			WpRendering::Data::PipelineState p_pso,
			const WpMaths::FVector3& p_position,
			const WpMaths::FQuaternion& p_rotation,
			float p_radius,
			const WpMaths::FVector3& p_color,
			float p_lineWidth = 1.0f,
			bool p_depthTest = true
		);

		/**
		* Draw a capsule in world space
		* @param p_pso
		* @param p_position
		* @param p_rotation
		* @param p_radius
		* @param p_height
		* @param p_color
		* @param p_lineWidth
		*/
		void DrawCapsule(
			WpRendering::Data::PipelineState p_pso,
			const WpMaths::FVector3& p_position,
			const WpMaths::FQuaternion& p_rotation,
			float p_radius,
			float p_height,
			const WpMaths::FVector3& p_color,
			float p_lineWidth = 1.0f,
			bool p_depthTest = true
		);

	protected:
		virtual void OnBeginFrame(const Data::FrameDescriptor& p_frameDescriptor) override;

	private:
		WpRendering::Resources::Shader* m_lineShader = nullptr;

		std::unique_ptr<WpRendering::Resources::Mesh> m_lineMesh;
		std::unique_ptr<WpRendering::Data::Material> m_lineMaterial;
	};
}