/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <WpTools/Eventing/Event.h>
#include <WpTools/Utils/GUID.h>

#include "WpCore/ECS/Components/AComponent.h"
#include "WpCore/ECS/Components/CTransform.h"
#include "WpCore/ECS/Components/Behaviour.h"
#include "WpCore/ECS/PrefabOverride.h"
#include "WpCore/API/ISerializable.h"

namespace WpCore::ECS
{
	/**
	* The Actor is the main class of the ECS, it corresponds to the entity and is
	* composed of componenents and behaviours (scripts)
	*/
	class Actor : public API::ISerializable
	{
	public:
		/**
		* Constructor of the actor. It will automatically add a transform component
		* @param p_actorID
		* @param p_name
		* @param p_tag
		* @param p_playing
		*/
		Actor(int64_t p_actorID, const std::string& p_name, const std::string& p_tag, bool& p_playing);

		/**
		* Destructor of the actor instance. Force invoke ComponentRemovedEvent and BehaviourRemovedEvent
		* for every components and behaviours
		*/
		virtual ~Actor() override;

		/**
		* Return the current name of the actor
		*/
		const std::string& GetName() const;

		/**
		* Return the current tag of the actor
		*/
		const std::string& GetTag() const;

		/**
		* Defines a new name for the actor
		* @param p_name
		*/
		void SetName(const std::string& p_name);

		/**
		* Defines a new tag for the actor
		* @param p_tag
		*/
		void SetTag(const std::string& p_tag);

		/**
		* Enable or disable the actor
		* @param p_active
		*/
		void SetActive(bool p_active);

		/**
		* Returns true if the actor is active, ignoring his parent (if any) active state
		*/
		bool IsSelfActive() const;

		/**
		* Returns true if the actor is and his recursive parents (if any) are active
		*/
		bool IsActive() const;

		/**
		* Defines a new ID for the actor
		* @param p_id
		*/
		void SetID(int64_t p_id);

		/**
		* Defines a new GUID for the actor
		* @note DO NOTE USE unless you know what you're doing!
		* @param p_guid
		*/
		void SetGUID(uint64_t p_guid);

		/**
		* Returns the ID of the actor
		*/
		int64_t GetID() const;

		/**
		* Returns the globally unique identifier of this actor.
		* Assigned once at creation and preserved through serialization.
		*/
		uint64_t GetGUID() const;

		/**
		* Returns a counter that is incremented every time any actor GUID is assigned.
		*
		* GUIDs are not immutable in practice: deserialization and duplication assign them
		* after the actor exists. Anything that indexes actors by GUID (Scene, asset
		* references) can compare this value with the one it built its index with instead of
		* being notified by every path that writes a GUID.
		*/
		static uint64_t GetGUIDGeneration();

		/**
		* Defines the prefab source path for this actor.
		* An empty path means this actor is not linked to a prefab source.
		* @param p_prefabSource
		*/
		void SetPrefabSource(const std::string& p_prefabSource);

		/**
		* Returns the prefab source path for this actor.
		*/
		const std::string& GetPrefabSource() const;

		/**
		* Returns true if this actor is linked to a prefab source.
		*/
		bool HasPrefabSource() const;

		/**
		* Defines the prefab node GUID for this actor.
		* This GUID identifies which prefab node this actor instance comes from.
		* @param p_prefabNodeGUID
		*/
		void SetPrefabNodeGUID(uint64_t p_prefabNodeGUID);

		/**
		* Returns the prefab node GUID for this actor.
		* A value of 0 means no prefab node GUID is assigned.
		*/
		uint64_t GetPrefabNodeGUID() const;

		/**
		* Returns true if this actor has a prefab node GUID assigned.
		*/
		bool HasPrefabNodeGUID() const;

		/**
		* Returns true if this actor is an instance of a prefab
		*/
		bool IsPrefabInstance() const;

		/**
		* Returns the overrides applied on top of the prefab this actor comes from.
		* Overrides are serialized with the actor so the scene remains self-contained.
		*/
		const std::vector<PrefabOverride>& GetPrefabOverrides() const;

		/**
		* Replaces the overrides of this actor
		* @param p_overrides
		*/
		void SetPrefabOverrides(std::vector<PrefabOverride> p_overrides);

		/**
		* Adds (or updates) an override on this actor
		* @param p_override
		*/
		void AddPrefabOverride(PrefabOverride p_override);

		/**
		* Removes every override of this actor
		*/
		void ClearPrefabOverrides();

		/**
		* Returns true if this actor has at least one override
		*/
		bool HasPrefabOverrides() const;

		/**
		* Returns true if this actor comes from a scene that tracks prefab overrides.
		* Older scenes did not store overrides: their instances are left untouched to avoid data loss.
		*/
		bool ArePrefabOverridesTracked() const;

		/**
		* Breaks the link between this actor and its prefab (The actor becomes a plain actor)
		* @param p_recursive (Also unpack the children)
		*/
		void UnpackPrefab(bool p_recursive = true);

		/**
		* Set an actor as the parent of this actor.
		*
		* The actor keeps its current world transform (the local transform is recomputed
		* against the new parent) and its parent ID is refreshed, so serialization stays
		* correct even if the parent ID was reassigned after it was loaded.
		*
		* A call that would create a cycle in the hierarchy (parenting an actor to itself or
		* to one of its own descendants) is refused with an error and leaves the hierarchy
		* untouched: a cycle would make the recursive traversals (ForEachChildRecursive,
		* destruction, transforms) never terminate.
		*
		* Parenting an actor to the parent it already has does nothing: it must not fire the
		* detach/attach events nor move the actor to the end of the parent's children.
		* @param p_parent
		*/
		void SetParent(Actor& p_parent);

		/**
		* Detach from the parent (No-op, and no event, when the actor has no parent)
		*/
		void DetachFromParent();

		/**
		* Returns true if this actor transform is descendant of the actor
		* @param p_actor
		*/
		bool IsDescendantOf(const Actor* p_actor) const;

		/**
		* Returns true if the actor has a parent
		*/
		bool HasParent() const;

		/**
		* Returns the parents of this actor (Or nullptr if no parent)
		*/
		Actor* GetParent() const;

		/**
		* Returns the ID of the parent of this actor (0 when it has none).
		*
		* While a parent is attached this is read from the live parent, so it cannot go stale
		* when an ID is reassigned (Clone, editor duplication, deserialization). The stored
		* value is only the identity read from, or to be written to, a file.
		*/
		int64_t GetParentID() const;

		/**
		* Returns the children of this actor
		* @note Prefer the const overload for read only access: the mutable one lets a caller
		* insert or drop entries behind the actor's back, leaving children that believe they
		* have a parent that does not list them. SetParent/DetachFromParent keep both sides
		* consistent.
		*/
		std::vector<Actor*>& GetChildren();

		/**
		* Returns a const reference to the children of this actor
		*/
		const std::vector<Actor*>& GetChildren() const;

		/**
		* Returns the number of direct children of this actor
		*/
		uint32_t GetChildrenCount() const;

		/**
		* Finds a child actor by name
		* @param p_name
		* @param p_recursive
		*/
		Actor* FindChild(const std::string& p_name, bool p_recursive) const;

		/**
		* Mark the actor (and its whole subtree) as destroyed.
		*
		* Deferred on purpose: nothing is deallocated here, so this is safe from inside a
		* component or behaviour callback and from inside a loop over the actors of the
		* scene. The scene deletes the actor later, in Scene::CollectGarbages, and that is
		* where the destruction callbacks run. Calling it twice is harmless.
		* @note For the immediate variant see Scene::DestroyActorImmediate
		*/
		void MarkAsDestroy();

		/**
		* Returns true if the actor is not marked as destroyed.
		*
		* A marked actor stops receiving per frame callbacks immediately (Scene::Update and
		* friends skip it) but is only deleted by Scene::CollectGarbages, at the end of the
		* frame: its OnDisable/OnDestroy, its DestroyedEvent and the release of its components
		* all happen there. Until then IsAlive() is the way for a caller to tell "this actor
		* is on its way out" from "this actor is fine".
		*/
		bool IsAlive() const;

		/**
		* Defines if the actor is sleeping or not.
		* A sleeping actor will not trigger methods suchs as OnEnable, OnDisable and OnDestroyed
		* @param p_sleeping
		*/
		void SetSleeping(bool p_sleeping);

		/**
		* Called when the scene start or when the actor gets enabled for the first time during play mode
		* This method will always be called in an ordered triple:
		* - OnAwake()
		* - OnEnable()
		* - OnStart()
		*/
		void OnAwake();

		/**
		* Called when the scene start or when the actor gets enabled for the first time during play mode
		* This method will always be called in an ordered triple:
		* - OnAwake()
		* - OnEnable()
		* - OnStart()
		*/
		void OnStart();

		/**
		* Called when the actor gets enabled (SetActive set to true) or at scene start if the actor is hierarchically active.
		* This method can be called in an ordered triple at scene start:
		* - OnAwake()
		* - OnEnable()
		* - OnStart()
		* Or can be called solo if the actor hierarchical active state changed to true and the actor already gets awaked
		* Conditions:
		* - Play mode only
		*/
		void OnEnable();

		/**
		* Called when the actor hierarchical active state changed to false or gets destroyed while being hierarchically active
		* Conditions:
		* - Play mode only
		*/
		void OnDisable();

		/**
		* Called when the actor gets destroyed if it has been awaked
		* Conditions:
		* - Play mode only
		*/
		void OnDestroy();

		/**
		* Called every frame
		* @param p_deltaTime
		*/
		void OnUpdate(float p_deltaTime);

		/**
		* Called every physics frame
		* @param p_deltaTime
		*/
		void OnFixedUpdate(float p_deltaTime);

		/**
		* Called every frame after OnUpdate
		* @param p_deltaTime
		*/
		void OnLateUpdate(float p_deltaTime);

		/**
		* Called when the actor enter in collision with another physical object
		* @param p_otherObject
		*/
		void OnCollisionEnter(Components::CPhysicalObject& p_otherObject);

		/**
		* Called when the actor is in collision with another physical object
		* @param p_otherObject
		*/
		void OnCollisionStay(Components::CPhysicalObject& p_otherObject);

		/**
		* Called when the actor exit from collision with another physical object
		* @param p_otherObject
		*/
		void OnCollisionExit(Components::CPhysicalObject& p_otherObject);

		/**
		* Called when the actor enter in collision with another physical object
		* (Provides the contact point, normal and impulse)
		* @param p_otherObject
		* @param p_contact
		*/
		void OnContactEnter(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact);

		/**
		* Called when the actor is in collision with another physical object
		* (Provides the contact point, normal and impulse)
		* @param p_otherObject
		* @param p_contact
		*/
		void OnContactStay(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact);

		/**
		* Called when the actor exit from collision with another physical object
		* (Provides the last known contact point, normal and impulse)
		* @param p_otherObject
		* @param p_contact
		*/
		void OnContactExit(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact);

		/**
		* Called when the actor enter in trigger with another physical object
		* @param p_otherObject
		*/
		void OnTriggerEnter(Components::CPhysicalObject& p_otherObject);

		/**
		* Called when the actor is in trigger with another physical object
		* @param p_otherObject
		*/
		void OnTriggerStay(Components::CPhysicalObject& p_otherObject);

		/**
		* Called when the actor exit from trigger with another physical object
		* @param p_otherObject
		*/
		void OnTriggerExit(Components::CPhysicalObject& p_otherObject);

		/**
		* Add a component to the actor (Or return the component if already existing)
		* @param p_args (Parameter pack forwared to the component constructor)
		*/
		template<typename T, typename ... Args>
		T& AddComponent(Args&&... p_args);

		/**
		* Remove the given component
		*/
		template<typename T>
		bool RemoveComponent();

		/**
		* Remove the component by refering to the given instance
		* @param p_component
		*/
		bool RemoveComponent(WpCore::ECS::Components::AComponent& p_component);

		/**
		* Try to get a component by its serialized type name (Returns nullptr on failure)
		* @param p_typeName
		*/
		Components::AComponent* GetComponentByTypeName(const std::string& p_typeName) const;

		/**
		* Enables or disables the given component.
		* Disabled components are kept, serialized and displayed, but they do not receive lifecycle calls.
		* @param p_component
		* @param p_enabled
		*/
		void SetComponentEnabled(Components::AComponent& p_component, bool p_enabled);

		/**
		* Returns true if the given component belongs to this actor and is enabled
		* @param p_component
		*/
		bool IsComponentEnabled(const Components::AComponent& p_component) const;

		/**
		* Returns the number of components of this actor
		*/
		size_t GetComponentCount() const;

		/**
		* Applies the structural changes (components and behaviours added or removed) that
		* were requested while this actor was dispatching a callback.
		*
		* Removing a component from inside a callback (OnUpdate, a collision, OnEnable) is a
		* normal thing for a script to do, but doing it immediately would destroy the object
		* the dispatch is walking over. Those calls are queued instead: the component keeps
		* living (and stops receiving callbacks) until the outermost dispatch of this actor
		* ends, and this method applies the queue at that point. It is called automatically;
		* calling it from outside a dispatch is harmless and does nothing.
		*/
		void FlushPendingChanges();

		/**
		* Returns true while this actor is dispatching a callback to its components or
		* behaviours (inside that window removals are queued, not applied)
		*/
		bool IsDispatching() const;

		/**
		* Calls the given callback for every component of this actor
		* @param p_callback
		*/
		void ForEachComponent(const std::function<void(Components::AComponent&)>& p_callback) const;

		/**
		* Calls the given callback for every child of this actor, recursively
		* @param p_callback
		*/
		void ForEachChildRecursive(const std::function<void(Actor&)>& p_callback);

		/**
		* Creates a deep copy of this actor (Components and behaviours included).
		* The copy has no parent nor children and receives a brand new GUID.
		* @param p_newActorID
		*/
		Actor* Clone(int64_t p_newActorID) const;

		/**
		* Try to get the given component (Returns nullptr on failure)
		* @note Deliberately returns a mutable pointer from a const actor: the actor's
		* constness describes the actor's own state (transform, name, GUID), not the state of
		* the components it owns, and systems routinely receive a const actor and still tick
		* its components. Read only access is expressed by the component type, not by this
		* pointer.
		*/
		template<typename T>
		T* GetComponent() const;

		/**
		* Returns a reference to the vector of components
		* @note Prefer the const overload (or ForEachComponent) for read only access: the
		* mutable one lets any caller reorder or drop components behind the actor's back,
		* skipping the lifecycle (OnDestroy, ComponentRemovedEvent) of what it removes
		*/
		std::vector<std::shared_ptr<Components::AComponent>>& GetComponents();

		/**
		* Returns a const reference to the vector of components
		*/
		const std::vector<std::shared_ptr<Components::AComponent>>& GetComponents() const;

		/**
		* Returns true if the actor has (at least) one component of the given type
		*/
		template<typename T>
		bool HasComponent() const;

		/**
		* Add a behaviour to the actor
		* @param p_name
		*/
		Components::Behaviour& AddBehaviour(const std::string& p_name);

		/**
		* Remove a behaviour by refering to the given instance
		* @param p_behaviour
		*/
		bool RemoveBehaviour(Components::Behaviour& p_behaviour);

		/**
		* Remove a behaviour by refering to his name
		* @param p_name
		*/
		bool RemoveBehaviour(const std::string& p_name);

		/**
		* Rename a behaviour, preserving its position in the ordering
		* @param p_previousName
		* @param p_newName
		*/
		bool RenameBehaviour(const std::string& p_previousName, const std::string& p_newName);

		/**
		* Try to get the given behaviour (Returns nullptr on failure)
		* @param p_name
		*/
		Components::Behaviour* GetBehaviour(const std::string& p_name);

		/**
		* Returns a reference to the vector of behaviours
		*/
		std::unordered_map<std::string, Components::Behaviour>& GetBehaviours();

		/**
		* Returns the ordered list of behaviour names (display/serialization order)
		*/
		std::vector<std::string>& GetBehavioursOrder();

		/**
		* Serialize all the components
		*/
		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_actorsRoot) override;

		/**
		* Deserialize all the components
		*/
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_actorsRoot) override;

	private:
		/**
		 * @brief Deleted copy constructor
		 * @param p_actor
		 */
		Actor(const Actor& p_actor) = delete;

		void RecursiveActiveUpdate();
		void RecursiveWasActiveUpdate();

		/**
		* Returns the list of behaviours to dispatch a callback to, in the same order as
		* serialization (m_behavioursOrder) instead of the hash order of the map.
		* The list is taken by pointer and returned by value: a callback is allowed to add
		* or remove behaviours (or to re-enter the actor lifecycle), which would invalidate
		* both an iterator into the map and a shared buffer.
		*/
		std::vector<Components::Behaviour*> BehaviourDispatchList(bool p_onlyAwaked);

		/**
		* Returns true if the given component is owned by this actor
		* @param p_component
		*/
		bool OwnsComponent(const Components::AComponent& p_component) const;

		/**
		* Raises the dispatch depth for its lifetime and applies the pending removals when
		* the outermost dispatch ends. Nested dispatches (a behaviour calling OnEnable on
		* its own actor, for example) only apply them once, at the end of the last one.
		*/
		class DispatchScope
		{
		public:
			explicit DispatchScope(Actor& p_actor);
			~DispatchScope();

			DispatchScope(const DispatchScope&) = delete;
			DispatchScope& operator=(const DispatchScope&) = delete;

		private:
			Actor& m_actor;
		};

		/**
		* Removal paths used by FlushPendingChanges: they apply the removal directly,
		* without going through the queue again
		*/
		bool RemoveComponentNow(Components::AComponent& p_component);
		bool RemoveBehaviourNow(const std::string& p_name);

	public:
		/* Some events that are triggered when an action occur on the actor instance */
		WpTools::Eventing::Event<Components::AComponent&>	ComponentAddedEvent;
		WpTools::Eventing::Event<Components::AComponent&>	ComponentRemovedEvent;
		WpTools::Eventing::Event<Components::Behaviour&>	BehaviourAddedEvent;
		WpTools::Eventing::Event<Components::Behaviour&>	BehaviourRemovedEvent;

		/* Some events that are triggered when an action occur on any actor */
		static WpTools::Eventing::Event<Actor&>				DestroyedEvent;
		static WpTools::Eventing::Event<Actor&>				CreatedEvent;
		/* Fired with (child, parent) once the link exists */
		static WpTools::Eventing::Event<Actor&, Actor&>		AttachEvent;

		/* Fired with the child once its link to the parent is about to be removed */
		static WpTools::Eventing::Event<Actor&>				DetachEvent;

	private:
		/* Settings */
		std::string		m_name;
		std::string		m_tag;
		bool			m_active = true;
		bool&			m_playing;

		/* Internal settings */
		int64_t		m_actorID;
		uint64_t	m_guid;
		std::string	m_prefabSource;
		uint64_t	m_prefabNodeGUID = 0;
		std::vector<PrefabOverride> m_prefabOverrides;
		bool m_prefabOverridesTracked = false;
		bool		m_destroyed = false;
		bool	m_sleeping = true;
		bool	m_awaked = false;
		bool	m_started = false;
		bool	m_wasActive = false;

		/* Parenting system stuff */
		int64_t					m_parentID = 0;
		Actor*					m_parent = nullptr;
		std::vector<Actor*>		m_children;

		/* Actors components */
		std::vector<std::shared_ptr<Components::AComponent>> m_components;
		std::unordered_map<std::string, Components::Behaviour> m_behaviours;
		std::vector<std::string> m_behavioursOrder;

		/* Deferred structural changes (see FlushPendingChanges) */
		uint32_t m_dispatchDepth = 0;
		std::vector<std::shared_ptr<Components::AComponent>> m_pendingComponentRemoval;
		std::vector<std::string> m_pendingBehaviourRemoval;
		std::vector<std::shared_ptr<Components::AComponent>> m_pendingComponentWake;
		std::vector<std::string> m_pendingBehaviourWake;

	public:
		Components::CTransform& transform;
	};
}

#include "WpCore/ECS/Actor.inl"
