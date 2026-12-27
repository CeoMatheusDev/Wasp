/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string_view>

#include <WpRendering/Data/FeatureSet.h>

namespace WpCore::ECS::Components { class CSkinnedMeshRenderer; }
namespace WpRendering::Entities { struct Drawable; }

namespace WpCore::Rendering::SkinningUtils
{
	inline constexpr std::string_view kFeatureName = "SKINNING";

	/**
	* Returns true when a skinned renderer can provide valid skinning data.
	* @param p_renderer
	*/
	bool IsSkinningActive(const WpCore::ECS::Components::CSkinnedMeshRenderer* p_renderer);

	/**
	* Builds a feature set containing the skinning feature.
	* @param p_baseFeatures
	*/
	WpRendering::Data::FeatureSet BuildFeatureSet(const WpRendering::Data::FeatureSet* p_baseFeatures = nullptr);

	/**
	* Adds the skinning descriptor to the target drawable.
	* @param p_drawable
	* @param p_renderer
	*/
	void ApplyDescriptor(
		WpRendering::Entities::Drawable& p_drawable,
		const WpCore::ECS::Components::CSkinnedMeshRenderer& p_renderer
	);

	/**
	* Applies both feature override and skinning descriptor to a drawable.
	* @param p_drawable
	* @param p_renderer
	* @param p_baseFeatures
	*/
	void ApplyToDrawable(
		WpRendering::Entities::Drawable& p_drawable,
		const WpCore::ECS::Components::CSkinnedMeshRenderer& p_renderer,
		const WpRendering::Data::FeatureSet* p_baseFeatures = nullptr
	);
}
