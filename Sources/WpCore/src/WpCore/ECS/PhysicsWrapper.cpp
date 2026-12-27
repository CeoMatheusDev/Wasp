/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpCore/ECS/PhysicsWrapper.h"

#include "WpCore/Global/ServiceLocator.h"

#include <WpPhysics/Core/PhysicsEngine.h>

std::optional<WpCore::ECS::PhysicsWrapper::RaycastHit> WpCore::ECS::PhysicsWrapper::Raycast(WpMaths::FVector3 p_origin, WpMaths::FVector3 p_direction, float p_distance)
{
	if (auto result = WPSERVICE(WpPhysics::Core::PhysicsEngine).Raycast(p_origin, p_direction, p_distance))
	{
		RaycastHit finalResult;

		finalResult.FirstResultObject = std::addressof(result.value().FirstResultObject->GetUserData<std::reference_wrapper<Components::CPhysicalObject>>().get());
		for (auto object : result.value().ResultObjects)
			finalResult.ResultObjects.push_back(std::addressof(object->GetUserData<std::reference_wrapper<Components::CPhysicalObject>>().get()));

		return finalResult;
	}
	else
		return {};
}
