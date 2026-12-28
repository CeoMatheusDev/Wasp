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

	/**
	* Returns the light that owns the shadow map of the current frame, or an empty
	* optional when no light casts shadows.
	*
	* There is a single shadow map for the whole frame: the shadow pass renders one
	* light into it, the shadow feature hands that same light's texture and
	* light-space matrix to the receiving materials, and the light SSBO tells the
	* shader which light is allowed to read it. Those three have to describe the
	* same light, so the choice is made here, once, and every one of them asks for
	* it instead of re-deriving a rule of its own (which is how the map used to end
	* up containing one light's depth while being sampled with another light's
	* matrix).
	*
	* The first light with castShadows set wins, in the order the lights are uploaded
	* in, so the answer does not depend on which feature asks first. Directional and
	* spot lights can own it (a spot light renders its cone through a perspective
	* projection); point lights cannot, because they would need a cube map.
	*/
	WpTools::Utils::OptRef<WpRendering::Entities::Light> FindShadowMapOwner(const LightingRenderFeature::LightSet& p_lights);
}
