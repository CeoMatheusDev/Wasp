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

bool WpCore::ECS::Components::AComponent::IsDestroyed() const
{
	return m_destroyed;
}

bool WpCore::ECS::Components::AComponent::IsLive() const
{
	return m_live;
}

bool WpCore::ECS::Components::AComponent::IsPendingRemoval() const
{
	return m_pendingRemoval;
}

bool WpCore::ECS::Components::AComponent::IsAwaked() const
{
	return m_awaked;
}

void WpCore::ECS::Components::AComponent::NotifyAwaked()
{
	if (!m_awaked)
	{
		m_awaked = true;
		OnAwake();
	}
}

void WpCore::ECS::Components::AComponent::NotifyEnabled()
{
	NotifyAwaked();

	if (!m_live)
	{
		m_live = true;
		OnEnable();
	}

	NotifyStarted();
}

void WpCore::ECS::Components::AComponent::NotifyStarted()
{
	if (!m_started)
	{
		m_started = true;
		OnStart();
	}
}

void WpCore::ECS::Components::AComponent::NotifyDisabled()
{
	if (m_live)
	{
		m_live = false;
		OnDisable();
	}
}

void WpCore::ECS::Components::AComponent::NotifyDestroyed()
{
	if (m_destroyed)
	{
		return;
	}

	m_destroyed = true;

	NotifyDisabled();

	/* A component that was never awaked never ran OnStart, so it has nothing to
	 * release: it was only constructed (and possibly deserialized). */
	if (m_awaked)
	{
		OnDestroy();
	}
}

WpCore::ECS::Components::AComponent::~AComponent()
{
	/* Nothing to do for a component that was already destroyed: Actor::RemoveComponent and
	 * Actor::OnDestroy run NotifyDestroyed() on the live object, where the virtual calls
	 * reach the derived type.
	 *
	 * It is kept here for the components removed by paths that bypass the actor (a
	 * container released directly, for example), knowing that a virtual call made from a
	 * destructor only reaches the class being destroyed: OnDisable/OnDestroy called from
	 * here would run AComponent's empty ones, never the derived overrides. That is also
	 * why the lifecycle is driven by the owner actor and not by the destructor. */
	NotifyDestroyed();
}
