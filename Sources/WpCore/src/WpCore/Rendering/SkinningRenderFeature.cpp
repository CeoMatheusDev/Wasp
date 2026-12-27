/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <string>

#include <WpRendering/Context/Driver.h>

#include <WpCore/Rendering/SkinningDrawableDescriptor.h>
#include <WpCore/Rendering/SkinningRenderFeature.h>
#include <WpCore/Rendering/SkinningUtils.h>

namespace
{
	const std::string kSkinningFeatureName{ WpCore::Rendering::SkinningUtils::kFeatureName };
}

WpCore::Rendering::SkinningRenderFeature::SkinningRenderFeature(
	WpRendering::Core::CompositeRenderer& p_renderer,
	WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy,
	uint32_t p_bufferBindingPoint
) :
	ARenderFeature(p_renderer, p_executionPolicy),
	m_bufferBindingPoint(p_bufferBindingPoint)
{
	// Skinning palettes are uploaded through the driver global buffers
	// (set 1, binding 9), triple-buffered by frame slot.
}

uint32_t WpCore::Rendering::SkinningRenderFeature::GetBufferBindingPoint() const
{
	return m_bufferBindingPoint;
}

void WpCore::Rendering::SkinningRenderFeature::OnBeginFrame(const WpRendering::Data::FrameDescriptor& p_frameDescriptor)
{
	(void)p_frameDescriptor;
	m_skinningBufferIndex = (m_skinningBufferIndex + 1) % kSkinningBufferRingSize;

	m_lastUploaded = {};
	m_bound = {};
}

void WpCore::Rendering::SkinningRenderFeature::OnEndFrame()
{
	m_bound = {};
}

void WpCore::Rendering::SkinningRenderFeature::OnBeforeDraw(
	WpRendering::Data::PipelineState& p_pso,
	const WpRendering::Entities::Drawable& p_drawable
)
{
	(void)p_pso;

	WpTools::Utils::OptRef<const SkinningDrawableDescriptor> skinningDescriptor;
	const bool hasSkinningDescriptor = p_drawable.TryGetDescriptor<SkinningDrawableDescriptor>(skinningDescriptor);

	const bool usesSkinningVariant =
		(p_drawable.featureSetOverride.has_value() && p_drawable.featureSetOverride->contains(kSkinningFeatureName)) ||
		(p_drawable.material.has_value() && p_drawable.material->GetFeatures().contains(kSkinningFeatureName));

	if (!usesSkinningVariant)
	{
		return;
	}

	if (!hasSkinningDescriptor ||
		!skinningDescriptor->matrices ||
		skinningDescriptor->count == 0)
	{
		BindIdentityPalette();
		return;
	}

	const bool mustUpload =
		m_lastUploaded.ptr != skinningDescriptor->matrices ||
		m_lastUploaded.count != skinningDescriptor->count ||
		m_lastUploaded.poseVersion != skinningDescriptor->poseVersion;

	if (mustUpload)
	{
		const auto uploadSize = static_cast<uint64_t>(skinningDescriptor->count) * sizeof(WpMaths::FMatrix4);

		if (auto* driver = WpRendering::Context::Driver::GetInstance())
		{
			driver->UploadGlobalBuffer(
				WpRendering::Context::Driver::kGlobalBindingSkinningSSBO,
				VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
				skinningDescriptor->matrices,
				uploadSize
			);
		}

		m_lastUploaded = { skinningDescriptor->matrices, skinningDescriptor->count, skinningDescriptor->poseVersion };
	}

	const bool mustBindSkinningPalette =
		m_bound.type != EBoundPalette::SKINNING ||
		m_bound.ptr != skinningDescriptor->matrices ||
		m_bound.count != skinningDescriptor->count ||
		m_bound.poseVersion != skinningDescriptor->poseVersion;

	if (mustBindSkinningPalette)
	{
		// Already uploaded above (or in a previous draw of this frame):
		// the global descriptor set points at the current frame slot buffer.
		m_bound = { EBoundPalette::SKINNING, skinningDescriptor->matrices, skinningDescriptor->count, skinningDescriptor->poseVersion };
	}
}

void WpCore::Rendering::SkinningRenderFeature::BindIdentityPalette() const
{
	if (m_bound.type != EBoundPalette::IDENTITY)
	{
		const auto identity = WpMaths::FMatrix4::Transpose(WpMaths::FMatrix4::Identity);

		if (auto* driver = WpRendering::Context::Driver::GetInstance())
		{
			driver->UploadGlobalBuffer(
				WpRendering::Context::Driver::kGlobalBindingSkinningSSBO,
				VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
				&identity,
				sizeof(identity)
			);
		}

		m_bound = { EBoundPalette::IDENTITY };
	}
}
