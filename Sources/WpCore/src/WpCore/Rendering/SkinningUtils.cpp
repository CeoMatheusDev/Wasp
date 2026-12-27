/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cstdint>
#include <string>

#include <WpCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <WpCore/Rendering/SkinningDrawableDescriptor.h>
#include <WpCore/Rendering/SkinningUtils.h>
#include <WpRendering/Entities/Drawable.h>

bool WpCore::Rendering::SkinningUtils::IsSkinningActive(const WpCore::ECS::Components::CSkinnedMeshRenderer* p_renderer)
{
	return p_renderer && p_renderer->HasSkinningData();
}

WpRendering::Data::FeatureSet WpCore::Rendering::SkinningUtils::BuildFeatureSet(const WpRendering::Data::FeatureSet* p_baseFeatures)
{
	WpRendering::Data::FeatureSet features = p_baseFeatures ? *p_baseFeatures : WpRendering::Data::FeatureSet{};
	features.insert(std::string{ kFeatureName });
	return features;
}

void WpCore::Rendering::SkinningUtils::ApplyDescriptor(
	WpRendering::Entities::Drawable& p_drawable,
	const WpCore::ECS::Components::CSkinnedMeshRenderer& p_renderer
)
{
	const auto& boneMatrices = p_renderer.GetBoneMatricesTransposed();

	p_drawable.SetDescriptor<WpCore::Rendering::SkinningDrawableDescriptor>({
		.matrices = boneMatrices.data(),
		.count = static_cast<uint32_t>(boneMatrices.size()),
		.poseVersion = p_renderer.GetPoseVersion(),
		.boundsScale = p_renderer.GetMeshBoundsScale()
	});
}

void WpCore::Rendering::SkinningUtils::ApplyToDrawable(
	WpRendering::Entities::Drawable& p_drawable,
	const WpCore::ECS::Components::CSkinnedMeshRenderer& p_renderer,
	const WpRendering::Data::FeatureSet* p_baseFeatures
)
{
	p_drawable.featureSetOverride = BuildFeatureSet(p_baseFeatures);
	ApplyDescriptor(p_drawable, p_renderer);
}
