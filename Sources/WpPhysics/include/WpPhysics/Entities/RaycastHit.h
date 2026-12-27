/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <vector>

#include <WpPhysics/Entities/PhysicalObject.h>

namespace WpPhysics::Entities
{
	/**
	* Data structure that holds raycast hit information
	*/
	struct RaycastHit
	{
		Entities::PhysicalObject* FirstResultObject = nullptr;
		std::vector<Entities::PhysicalObject*> ResultObjects;
	};
}