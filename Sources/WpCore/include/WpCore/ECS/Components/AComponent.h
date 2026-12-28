/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpPhysics/Entities/ContactInfo.h>

#include "WpCore/API/IInspectorItem.h"

namespace WpCore::ECS { class Actor; }

namespace WpCore::ECS::Components
{
	class CPhysicalObject;

	/**
	* AComponent is the base class for any component.
	* A component is a set of data and behaviours (Entity-Component without systems) that is interpreted by the engine (Or the user)
	*/
	class AComponent : public API::IInspectorItem
	{
	public:
		/**
		* Constructor of a AComponent (Must be called by derived classes)
		* @param p_owner
		*/
		AComponent(ECS::Actor& p_owner);

		/**
		* Destroying a AComponent will call dervied classes destructors
		*/
		virtual ~AComponent();

		/**
		* Called when the scene start right before OnStart
		* It allows you to apply prioritized game logic on scene start
		*/
		virtual void OnAwake() {}

		/**
		* Called when the scene start right after OnAwake
		* It allows you to apply prioritized game logic on scene start
		*/
		virtual void OnStart() {}

		/**
		* Called when the components gets enabled (owner SetActive set to true) and after OnAwake() on scene starts
		*/
		virtual void OnEnable() {}

		/**
		* Called when the component gets disabled (owner SetActive set to false) and before OnDestroy() when the component get destroyed
		*/
		virtual void OnDisable() {}

		/**
		* Called when the components gets destroyed
		*/
		virtual void OnDestroy() {}

		/**
		* Called every frame
		* @param p_deltaTime
		*/
		virtual void OnUpdate(float p_deltaTime) {}

		/**
		* Called every physics frame
		* @param p_deltaTime
		*/
		virtual void OnFixedUpdate(float p_deltaTime) {}

		/**
		* Called every frame after OnUpdate
		* @param p_deltaTime
		*/
		virtual void OnLateUpdate(float p_deltaTime) {}

		/**
		* Called when the owner of this component enter in collision with another physical object
		* @param p_otherObject
		*/
		virtual void OnCollisionEnter(Components::CPhysicalObject& p_otherObject) {}

		/**
		* Called when the owner of this component is in collision with another physical object
		* @param p_otherObject
		*/
		virtual void OnCollisionStay(Components::CPhysicalObject& p_otherObject) {}

		/**
		* Called when the owner of this component exit from collision with another physical object
		* @param p_otherObject
		*/
		virtual void OnCollisionExit(Components::CPhysicalObject& p_otherObject) {}

		/**
		* Called when the owner of this component enter in collision with another physical object
		* (Provides the contact point, normal and impulse, contrary to OnCollisionEnter)
		* @param p_otherObject
		* @param p_contact
		*/
		virtual void OnContactEnter(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact) { OnCollisionEnter(p_otherObject); }

		/**
		* Called when the owner of this component is in collision with another physical object
		* (Provides the contact point, normal and impulse, contrary to OnCollisionStay)
		* @param p_otherObject
		* @param p_contact
		*/
		virtual void OnContactStay(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact) { OnCollisionStay(p_otherObject); }

		/**
		* Called when the owner of this component exit from collision with another physical object
		* (Provides the last known contact point, normal and impulse, contrary to OnCollisionExit)
		* @param p_otherObject
		* @param p_contact
		*/
		virtual void OnContactExit(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact) { OnCollisionExit(p_otherObject); }

		/**
		* Called when the owner of this component enter in trigger with another physical object
		* @param p_otherObject
		*/
		virtual void OnTriggerEnter(Components::CPhysicalObject& p_otherObject) {}

		/**
		* Called when the owner of this component is in trigger with another physical object
		* @param p_otherObject
		*/
		virtual void OnTriggerStay(Components::CPhysicalObject& p_otherObject) {}

		/**
		* Called when the owner of this component exit from trigger with another physical object
		* @param p_otherObject
		*/
		virtual void OnTriggerExit(Components::CPhysicalObject& p_otherObject) {}

		/**
		* Returns the name of the component
		*/
		virtual std::string GetName() = 0;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() = 0;

		/**
		* Returns true if the component is enabled.
		* A disabled component still exists and is still serialized, but it does not receive updates.
		*/
		bool IsEnabled() const;

		/**
		* Returns true if this component has already received its OnDestroy call.
		* A destroyed component keeps that state until it is deleted: the lifecycle never runs twice.
		*/
		bool IsDestroyed() const;

		/**
		* Returns true while the component is between OnEnable and OnDisable
		* (it received OnEnable and did not receive OnDisable yet).
		*/
		bool IsLive() const;

		/**
		* Returns true if the component already received OnAwake. A component added while
		* its actor is dispatching a callback is queued and only awakes when the dispatch
		* ends, so it is not updated before it exists for the scripts.
		*/
		bool IsAwaked() const;

		/**
		* Returns true when the component asked to be removed while its actor was
		* dispatching a callback. It is still owned by the actor and still valid until the
		* end of that dispatch (see Actor::FlushPendingChanges), but it no longer receives
		* callbacks.
		*/
		bool IsPendingRemoval() const;

		/* The four methods below are the lifecycle transitions of a component. They are
		 * driven by the owner actor (Actor::AddComponent, Actor::SetComponentEnabled,
		 * Actor::OnEnable and Actor::RemoveComponent) and each of them is idempotent, so
		 * an existing callback can never be called twice by two different code paths.
		 * A component that wants to react to those transitions overrides OnAwake,
		 * OnEnable, OnStart, OnDisable and OnDestroy, never these. */

		/**
		* Runs OnAwake, at most once per component
		*/
		void NotifyAwaked();

		/**
		* Runs the ordered triple OnAwake -> OnEnable -> OnStart.
		* OnAwake and OnStart run at most once, OnEnable runs on every transition.
		*/
		void NotifyEnabled();

		/**
		* Runs OnStart, at most once per component
		*/
		void NotifyStarted();

		/**
		* Runs OnDisable when the component is live (between OnEnable and OnDisable)
		*/
		void NotifyDisabled();

		/**
		* Runs OnDisable (when needed) then OnDestroy, at most once per component.
		* Called by the destructor: removing a component always ends its lifecycle exactly once.
		*/
		void NotifyDestroyed();

	public:
		ECS::Actor& owner;

	protected:
		/**
		* Enabled state of the component (Managed by the owner actor)
		*/
		bool m_enabled = true;

		/**
		* Lifecycle bookkeeping (Managed by the lifecycle transitions above)
		*/
		bool m_awaked = false;
		bool m_started = false;
		bool m_live = false;
		bool m_destroyed = false;
		bool m_pendingRemoval = false;

		friend class ECS::Actor;
	};

	template<typename T>
	struct ComponentTraits
	{
		static constexpr std::string_view Name = "Unknown Component Type";
	};
}