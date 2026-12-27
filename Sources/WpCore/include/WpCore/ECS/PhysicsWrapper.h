/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <optional>
#include <vector>

#include <WpPhysics/Entities/RaycastHit.h>

#include <WpMaths/FVector3.h>

#include "WpCore/ECS/Components/CPhysicalObject.h"

namespace WpCore::ECS
{
	/**
	* Simple class that contains wrappers for WpPhysics in an ECS style
	*/
	class PhysicsWrapper
	{
	public:
		/**
		* Simple data structure that wraps the physics RaycastHit with physics components
		*/
		struct RaycastHit
		{
			Components::CPhysicalObject* FirstResultObject = nullptr;
			std::vector<Components::CPhysicalObject*> ResultObjects;
		};

		/* Casts a ray against all Physical Object in the Scene and returns information on what was hit
		 * @param p_origin
		 * @param p_end
		 */
		static std::optional<RaycastHit> Raycast(WpMaths::FVector3 p_origin, WpMaths::FVector3 p_direction, float p_distance);
	};
}