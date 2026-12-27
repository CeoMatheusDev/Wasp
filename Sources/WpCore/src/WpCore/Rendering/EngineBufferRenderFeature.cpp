/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cstring>

#include <tracy/Tracy.hpp>

#include <WpCore/Rendering/EngineBufferRenderFeature.h>
#include <WpCore/Rendering/EngineDrawableDescriptor.h>
#include <WpRendering/Context/Driver.h>
#include <WpRendering/Core/CompositeRenderer.h>


WpCore::Rendering::EngineBufferRenderFeature::EngineBufferRenderFeature(
	WpRendering::Core::CompositeRenderer& p_renderer,
	WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
) :
	ARenderFeature(p_renderer, p_executionPolicy),
	m_startTime(std::chrono::high_resolution_clock::now())
{
}

void WpCore::Rendering::EngineBufferRenderFeature::SetCamera(const WpRendering::Entities::Camera& p_camera)
{
	m_uboData.viewMatrix = WpMaths::FMatrix4::Transpose(p_camera.GetViewMatrix());
	m_uboData.projectionMatrix = WpMaths::FMatrix4::Transpose(p_camera.GetProjectionMatrix());
	m_uboData.viewPosition = p_camera.GetPosition();

	UploadUBO();
}

void WpCore::Rendering::EngineBufferRenderFeature::OnBeginFrame(const WpRendering::Data::FrameDescriptor& p_frameDescriptor)
{
	WPASSERT(p_frameDescriptor.camera.has_value(), "Camera is not set in the frame descriptor");

	auto currentTime = std::chrono::high_resolution_clock::now();
	auto elapsedTime = std::chrono::duration_cast<std::chrono::duration<float>>(currentTime - m_startTime);

	m_uboData.viewMatrix = WpMaths::FMatrix4::Transpose(p_frameDescriptor.camera->GetViewMatrix());
	m_uboData.projectionMatrix = WpMaths::FMatrix4::Transpose(p_frameDescriptor.camera->GetProjectionMatrix());
	m_uboData.viewPosition = p_frameDescriptor.camera->GetPosition();
	m_uboData.elapsedTime = elapsedTime.count();

	UploadUBO();
}

void WpCore::Rendering::EngineBufferRenderFeature::OnEndFrame()
{
	// Global descriptor sets stay bound for the whole frame in Vulkan.
}

void WpCore::Rendering::EngineBufferRenderFeature::OnBeforeDraw(WpRendering::Data::PipelineState& p_pso, const WpRendering::Entities::Drawable& p_drawable)
{
	ZoneScoped;
	(void)p_pso;

	WpTools::Utils::OptRef<const EngineDrawableDescriptor> descriptor;

	if (p_drawable.TryGetDescriptor<EngineDrawableDescriptor>(descriptor))
	{
		m_uboData.modelMatrix = WpMaths::FMatrix4::Transpose(descriptor->modelMatrix);
		m_uboData.userMatrix = descriptor->userMatrix;

		UploadUBO();
	}
}

void WpCore::Rendering::EngineBufferRenderFeature::UploadUBO()
{
	if (auto* driver = WpRendering::Context::Driver::GetInstance())
	{
		driver->UploadGlobalBuffer(
			WpRendering::Context::Driver::kGlobalBindingEngineUBO,
			VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			&m_uboData,
			sizeof(m_uboData)
		);
	}
}
