/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpCore/ECS/Components/AComponent.h"
#include "WpCore/ECS/Actor.h"

WpCore::ECS::Components::AComponent::AComponent(ECS::Actor& p_owner) : owner(p_owner)
{
}

bool WpCore::ECS::Components::AComponent::IsEnabled() const
{
	return m_enabled;
}

WpCore::ECS::Components::AComponent::~AComponent()
{
	if (owner.IsActive())
	{
		OnDisable();
		OnDestroy();
	}
}
