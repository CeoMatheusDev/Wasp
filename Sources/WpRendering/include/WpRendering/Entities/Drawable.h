/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Data/Describable.h>
#include <WpRendering/Types/EPrimitiveMode.h>
#include <WpRendering/Data/Material.h>
#include <WpRendering/Resources/IMesh.h>
#include <WpTools/Utils/OptRef.h>

namespace WpRendering::Entities
{
	/**
	* Drawable entity
	*/
	struct Drawable : public Data::Describable
	{
		WpTools::Utils::OptRef<WpRendering::Resources::IMesh> mesh;
		WpTools::Utils::OptRef<WpRendering::Data::Material> material;
		Data::StateMask stateMask;
		Types::EPrimitiveMode primitiveMode = Types::EPrimitiveMode::TRIANGLES;
		std::optional<std::string> pass = std::nullopt;
		std::optional<Data::FeatureSet> featureSetOverride = std::nullopt;
	};
}
