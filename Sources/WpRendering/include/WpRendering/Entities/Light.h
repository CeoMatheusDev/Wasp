/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Graphics/Framebuffer.h>

#include <WpMaths/FVector3.h>
#include <WpMaths/FMatrix4.h>
#include <WpMaths/FTransform.h>

#include <WpRendering/Data/FrameDescriptor.h>
#include <WpRendering/Entities/Camera.h>
#include <WpRendering/Entities/Entity.h>
#include <WpRendering/Resources/Texture.h>
#include <WpRendering/Settings/ELightType.h>

namespace WpRendering::Entities
{
	/**
	* Data structure that can represent any type of light
	*/
	struct Light : public Entity
	{
		WpMaths::FVector3 color{ 1.f, 1.f, 1.f };
		float intensity = 1.f;
		float constant = 0.0f;
		float linear = 0.0f;
		float quadratic = 1.0f;
		float cutoff = 12.f;
		float outerCutoff = 15.f;
		Settings::ELightType type = Settings::ELightType::POINT;

		bool castShadows = false;
		float shadowAreaSize = 50.0f;
		bool shadowFollowCamera = true;
		int16_t shadowMapResolution = 8192;

		std::unique_ptr<Graphics::Framebuffer> shadowBuffer;
		std::optional<WpRendering::Entities::Camera> shadowCamera;
		std::optional<WpMaths::FMatrix4> lightSpaceMatrix;

		/**
		* Generate and cache light space matrix for the light
		* @note Directional lights get an orthographic camera covering shadowAreaSize
		* around the view camera (optionally following and snapping to the texel grid);
		* spot lights get a perspective camera covering the cone, from the light
		* position, up to the light's effect range
		*/
		void PrepareForShadowRendering(const WpRendering::Data::FrameDescriptor& p_frameDescriptor);

		/**
		* Returns true if the light is setup for shadow rendering
		*/
		bool IsSetupForShadowRendering() const;

		/**
		* Generate the light matrix, ready to send to the GPU
		* @param p_ownsShadowMap Tells whether this light owns the (single) shadow map
		* of the frame. The "has shadow" flag packed for the shader is
		* castShadows && p_ownsShadowMap: a light may be flagged as a caster and still
		* not own the map, and it must not sample a map that was rendered from another
		* light's point of view. Set to true by callers that never share a shadow map.
		*/
		WpMaths::FMatrix4 GenerateMatrix(bool p_ownsShadowMap = true) const;

		/**
		* Calculate the light effect range from the quadratic falloff equation
		*/
		float CalculateEffectRange() const;
	};
}
