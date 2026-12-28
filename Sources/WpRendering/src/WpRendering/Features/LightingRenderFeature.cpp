/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cmath>

#include "WpRendering/Features/LightingRenderFeature.h"
#include "WpRendering/Context/Driver.h"
#include "WpRendering/Core/CompositeRenderer.h"

WpRendering::Features::LightingRenderFeature::LightingRenderFeature(
	Core::CompositeRenderer& p_renderer,
	WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy,
	uint32_t p_bufferBindingPoint
) :
	ARenderFeature(p_renderer, p_executionPolicy),
	m_bufferBindingPoint(p_bufferBindingPoint)
{
	// The light SSBO is uploaded through the driver global buffers (set 1, binding 8).
}

bool IsLightInFrustum(const WpRendering::Entities::Light& p_light, const WpRendering::Data::Frustum& p_frustum)
{
	const auto& position = p_light.transform->GetWorldPosition();
	const auto effectRange = p_light.CalculateEffectRange();

	// We always consider lights that have an +inf range (Not necessary to test if they are in frustum)
	const bool isOmniscientLight = std::isinf(effectRange);

	return
		isOmniscientLight ||
		p_frustum.SphereInFrustum(position.x, position.y, position.z, effectRange);
}

void WpRendering::Features::LightingRenderFeature::Bind() const
{
	// Global buffers are bound through descriptor sets by the driver:
	// nothing to do here (the upload happened in OnBeginFrame).
}

uint32_t WpRendering::Features::LightingRenderFeature::GetBufferBindingPoint() const
{
	return m_bufferBindingPoint;
}

WpTools::Utils::OptRef<WpRendering::Entities::Light> WpRendering::Features::FindShadowMapOwner(
	const LightingRenderFeature::LightSet& p_lights
)
{
	for (auto lightReference : p_lights)
	{
		auto& light = lightReference.get();

		const bool supportedCaster =
			light.type == Settings::ELightType::DIRECTIONAL ||
			light.type == Settings::ELightType::SPOT;

		if (light.castShadows && supportedCaster)
		{
			return light;
		}
	}

	return std::nullopt;
}

void WpRendering::Features::LightingRenderFeature::OnBeginFrame(const Data::FrameDescriptor& p_frameDescriptor)
{
	WPASSERT(m_renderer.HasDescriptor<LightingDescriptor>(), "Cannot find LightingDescriptor attached to this renderer");

	auto& lightDescriptor = m_renderer.GetDescriptor<LightingDescriptor>();
	auto& frameDescriptor = m_renderer.GetFrameDescriptor();

	std::vector<WpMaths::FMatrix4> lightMatrices;
	lightMatrices.reserve(lightDescriptor.lights.size());

	auto frustum = lightDescriptor.frustumOverride ?
		lightDescriptor.frustumOverride :
		frameDescriptor.camera->GetLightFrustum();

	const auto shadowMapOwner = FindShadowMapOwner(lightDescriptor.lights);

	for (auto light : lightDescriptor.lights)
	{
		if (!frustum || IsLightInFrustum(light.get(), frustum.value()))
		{
			const bool ownsShadowMap = shadowMapOwner && &shadowMapOwner.value() == &light.get();

			lightMatrices.push_back(light.get().GenerateMatrix(ownsShadowMap));
		}
	}

	if (auto* driver = Context::Driver::GetInstance())
	{
		const uint64_t byteSize = static_cast<uint64_t>(lightMatrices.size()) * sizeof(WpMaths::FMatrix4);
		if (byteSize > 0)
		{
			driver->UploadGlobalBuffer(
				Context::Driver::kGlobalBindingLightsSSBO,
				VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
				lightMatrices.data(),
				byteSize
			);
		}
	}

	Bind();
}

void WpRendering::Features::LightingRenderFeature::OnEndFrame()
{
	// Nothing to unbind: the global descriptor set stays bound for the whole frame.
}
