/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <array>
#include <cstdint>
#include <memory>

#include <WpMaths/FMatrix4.h>
#include <WpRendering/Features/ARenderFeature.h>
#include <WpRendering/Graphics/Buffer.h>

namespace WpCore::Rendering
{
	/**
	* Render feature responsible for uploading and binding skinning matrices.
	*/
	class SkinningRenderFeature : public WpRendering::Features::ARenderFeature
	{
	public:
		static constexpr uint32_t kDefaultBufferBindingPoint = 1;

		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		* @param p_bufferBindingPoint
		*/
		SkinningRenderFeature(
			WpRendering::Core::CompositeRenderer& p_renderer,
			WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy,
			uint32_t p_bufferBindingPoint = kDefaultBufferBindingPoint
		);

		/**
		* Returns the skinning buffer binding point
		*/
		uint32_t GetBufferBindingPoint() const;

	protected:
		virtual void OnBeginFrame(const WpRendering::Data::FrameDescriptor& p_frameDescriptor) override;
		virtual void OnEndFrame() override;
		virtual void OnBeforeDraw(WpRendering::Data::PipelineState& p_pso, const WpRendering::Entities::Drawable& p_drawable) override;

	private:
		void BindIdentityPalette() const;

	private:
		static constexpr uint32_t kSkinningBufferRingSize = 3;

		enum class EBoundPalette
		{
			NONE,
			IDENTITY,
			SKINNING
		};

		struct UploadedPaletteState
		{
			const WpMaths::FMatrix4* ptr = nullptr;
			uint32_t count = 0;
			uint64_t poseVersion = 0;
		};

		struct BoundPaletteState
		{
			EBoundPalette type = EBoundPalette::NONE;
			const WpMaths::FMatrix4* ptr = nullptr;
			uint32_t count = 0;
			uint64_t poseVersion = 0;
		};

		uint32_t m_bufferBindingPoint;
		mutable uint32_t m_skinningBufferIndex = kSkinningBufferRingSize - 1;


		UploadedPaletteState m_lastUploaded;
		mutable BoundPaletteState m_bound;
	};
}
