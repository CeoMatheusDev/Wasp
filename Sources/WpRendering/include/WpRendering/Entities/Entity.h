/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <memory>

#include <WpMaths/FTransform.h>
#include <WpTools/Utils/ReferenceOrValue.h>

namespace WpRendering::Entities
{
	/**
	* Represents an entity with a transformation in space
	*/
	struct Entity
	{
		WpTools::Utils::ReferenceOrValue<WpMaths::FTransform> transform;
	};
}
