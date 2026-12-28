/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <utility>

#include "WpCore/ECS/Actor.h"

namespace WpCore::ECS
{
	template<typename T, typename ...Args>
	inline T& WpCore::ECS::Actor::AddComponent(Args&& ...p_args)
	{
		static_assert(std::is_base_of<Components::AComponent, T>::value, "T should derive from AComponent");

		if (auto found = GetComponent<T>(); !found)
		{
			/* The component is constructed in place and its base reference is taken from the
			 * shared_ptr that owns it: the dynamic_cast/reinterpret_cast pair around it was
			 * pointless (T is known to derive from AComponent, see the static_assert above) */
			m_components.push_back(std::make_shared<T>(*this, std::forward<Args>(p_args)...));

			Components::AComponent& instance = *m_components.back();
			ComponentAddedEvent.Invoke(instance);

			if (m_playing && !m_sleeping && IsActive())
			{
				if (IsDispatching())
				{
					/* The actor is walking over its components right now: the new one is
					 * already in the list (GetComponent finds it, the caller keeps its
					 * reference), but it only awakes when the outermost dispatch ends, so it
					 * cannot receive OnUpdate before OnAwake nor re-enter the actor from
					 * inside its own loop */
					m_pendingComponentWake.push_back(m_components.back());
				}
				else
				{
					/* OnAwake -> OnEnable -> OnStart, each of them at most once */
					instance.NotifyEnabled();
				}
			}

			return static_cast<T&>(instance);
		}
		else
		{
			return *found;
		}
	}

	template<typename T>
	inline bool WpCore::ECS::Actor::RemoveComponent()
	{
		static_assert(std::is_base_of<Components::AComponent, T>::value, "T should derive from AComponent");
		static_assert(!std::is_same<Components::CTransform, T>::value, "You can't remove a CTransform from an actor");

		for (const auto& component : m_components)
		{
			if (auto* casted = dynamic_cast<T*>(component.get()); casted)
			{
				/* One removal path for both overloads: the lifecycle (OnDisable then
				 * OnDestroy), the removal event, the transform guard and the erase all live
				 * in the AComponent& overload */
				return RemoveComponent(*casted);
			}
		}

		return false;
	}

	template<typename T>
	inline bool WpCore::ECS::Actor::HasComponent() const
	{
		return GetComponent<T>() != nullptr;
	}

	template<typename T>
	inline T* Actor::GetComponent() const
	{
		static_assert(std::is_base_of<Components::AComponent, T>::value, "T should derive from AComponent");

		for (const auto& component : m_components)
		{
			if (auto* casted = dynamic_cast<T*>(component.get()); casted)
			{
				return casted;
			}
		}

		return nullptr;
	}
}
