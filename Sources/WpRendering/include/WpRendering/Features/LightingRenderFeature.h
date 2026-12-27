/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include "WpRendering/Core/CompositeRenderer.h"
#include "WpRendering/Features/ARenderFeature.h"
#include "WpRendering/Data/FrameInfo.h"
#include "WpRendering/Entities/Light.h"
#include "WpRendering/Data/Frustum.h"

#include <WpRendering/Graphics/Buffer.h>

namespace WpRendering::Features
{
	class LightingRenderFeature : public ARenderFeature
	{
	public:
		// TODO: Consider not using references here, but copying the light instead (should be fairly cheap and doesn't require to keep an instance outside of the scope)
		using LightSet = std::vector<std::reference_wrapper<WpRendering::Entities::Light>>;

		struct LightingDescriptor
		{
			LightSet lights;
			WpTools::Utils::OptRef<const WpRendering::Data::Frustum> frustumOverride;
		};

		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		* @param p_bufferBindingPoint
		*/
		LightingRenderFeature(
			WpRendering::Core::CompositeRenderer& p_renderer,
			WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy,
			uint32_t p_bufferBindingPoint = 0
		);

		/**
		* Bind the light buffer
		*/
		void Bind() const;

		/**
		* Returns the binding point of the light buffer
		*/
		uint32_t GetBufferBindingPoint() const;

	protected:
		virtual void OnBeginFrame(const Data::FrameDescriptor& p_frameDescriptor) override;
		virtual void OnEndFrame() override;

	private:
		uint32_t m_bufferBindingPoint;
		std::unique_ptr<Graphics::Buffer> m_lightBuffer;
	};
}
