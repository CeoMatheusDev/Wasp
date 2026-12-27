/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <chrono>
#include <map>
#include <stack>

#include <WpMaths/FMatrix4.h>
#include <WpMaths/FVector3.h>

#include <WpRendering/Features/ARenderFeature.h>
#include <WpRendering/Entities/Camera.h>

namespace WpCore::Rendering
{
	/**
	* Render feature handling engine buffer (UBO) updates
	*/
	class EngineBufferRenderFeature : public WpRendering::Features::ARenderFeature
	{
	public:
		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		*/
		EngineBufferRenderFeature(
			WpRendering::Core::CompositeRenderer& p_renderer,
			WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
		);

		/**
		* Replace the current camera data in the engine buffer by the provided camera
		* @param p_camera
		*/
		void SetCamera(const WpRendering::Entities::Camera& p_camera);

	protected:
		virtual void OnBeginFrame(const WpRendering::Data::FrameDescriptor& p_frameDescriptor) override;
		virtual void OnEndFrame() override;
		virtual void OnBeforeDraw(WpRendering::Data::PipelineState& p_pso, const WpRendering::Entities::Drawable& p_drawable) override;

	private:
		// CPU mirror of the EngineUBO std140 block (see EngineUBO.wpfxh):
		// mat4 model, mat4 view, mat4 projection, vec3 viewPos, float time, mat4 userMatrix.
		// The explicit padding reproduces the std140 layout (vec3 at offset 192,
		// time at 204, user matrix 16-aligned at 208, total size 272).
		struct EngineUBOData
		{
			WpMaths::FMatrix4 modelMatrix;
			WpMaths::FMatrix4 viewMatrix;
			WpMaths::FMatrix4 projectionMatrix;
			WpMaths::FVector3 viewPosition;
			float elapsedTime = 0.0f;
			std::byte padding[4] = {};
			WpMaths::FMatrix4 userMatrix;
		};

		void UploadUBO();

	protected:
		std::chrono::high_resolution_clock::time_point m_startTime;
		EngineUBOData m_uboData;
	};
}
