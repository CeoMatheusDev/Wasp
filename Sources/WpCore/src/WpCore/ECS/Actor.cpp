/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>

#include <tinyxml2.h>

#include <WpDebug/Logger.h>
#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/ComponentRegistry.h>
#include <WpCore/ECS/PrefabOverride.h>
#include <WpCore/ECS/Components/CAmbientBoxLight.h>
#include <WpCore/ECS/Components/CAmbientSphereLight.h>
#include <WpCore/ECS/Components/CAudioListener.h>
#include <WpCore/ECS/Components/CAudioSource.h>
#include <WpCore/ECS/Components/CCamera.h>
#include <WpCore/ECS/Components/CDirectionalLight.h>
#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/ECS/Components/CPhysicalBox.h>
#include <WpCore/ECS/Components/CPhysicalCapsule.h>
#include <WpCore/ECS/Components/CPhysicalSphere.h>
#include <WpCore/ECS/Components/CPointLight.h>
#include <WpCore/ECS/Components/CPostProcessStack.h>
#include <WpCore/ECS/Components/CReflectionProbe.h>
#include <WpCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <WpCore/ECS/Components/CSpotLight.h>

#include <iostream>

namespace
{
	/* Lifecycle calls are dispatched over a snapshot of the component list: a callback
	 * is allowed to add or remove components (or to destroy the actor), and iterating
	 * the live vector while a callback changes it would invalidate the iterator and
	 * destroy the object being called. The snapshot also keeps every component alive
	 * until the end of the dispatch. */
	std::vector<std::shared_ptr<WpCore::ECS::Components::AComponent>> ComponentsSnapshot(
		const std::vector<std::shared_ptr<WpCore::ECS::Components::AComponent>>& p_components
	)
	{
		std::vector<std::shared_ptr<WpCore::ECS::Components::AComponent>> snapshot;
		snapshot.reserve(p_components.size());

		for (const auto& component : p_components)
		{
			if (component)
			{
				snapshot.push_back(component);
			}
		}

		return snapshot;
	}
}

WpTools::Eventing::Event<WpCore::ECS::Actor&> WpCore::ECS::Actor::DestroyedEvent;
WpTools::Eventing::Event<WpCore::ECS::Actor&> WpCore::ECS::Actor::CreatedEvent;
WpTools::Eventing::Event<WpCore::ECS::Actor&, WpCore::ECS::Actor&> WpCore::ECS::Actor::AttachEvent;
WpTools::Eventing::Event<WpCore::ECS::Actor&> WpCore::ECS::Actor::DetachEvent;

namespace
{
	/* Incremented on every GUID assignment, so indexes keyed by GUID can tell whether they
	 * are still valid without being notified by every caller of SetGUID */
	uint64_t g_guidGeneration = 0;
}

WpCore::ECS::Actor::Actor(int64_t p_actorID, const std::string & p_name, const std::string & p_tag, bool& p_playing) :
	m_name(p_name),
	m_tag(p_tag),
	m_playing(p_playing),
	m_actorID(p_actorID),
	m_guid(WpTools::Utils::GenerateGUID()),
	transform(AddComponent<Components::CTransform>())
{
	CreatedEvent.Invoke(*this);
}

WpCore::ECS::Actor::~Actor()
{
	if (!m_sleeping)
	{
		if (IsActive())
			OnDisable();

		if (m_awaked && m_started)
			OnDestroy();
	}

	DestroyedEvent.Invoke(*this);

	std::vector<Actor*> toDetach = m_children;

	for (auto child : toDetach)
		child->DetachFromParent();

	toDetach.clear();

	DetachFromParent();

	std::for_each(m_components.begin(), m_components.end(), [&](std::shared_ptr<Components::AComponent> p_component) { ComponentRemovedEvent.Invoke(*p_component); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& p_behaviour) { BehaviourRemovedEvent.Invoke(std::ref(p_behaviour.second)); });

	/* Children are not owned by their parent: every actor is created by the scene and
	 * deleted by the scene (Scene::CollectGarbages, Scene::DestroyActorImmediate, Scene::~Scene),
	 * children included. They were detached above so none of them keeps a dangling
	 * parent pointer. The components and behaviours are released by their own
	 * shared_ptr / map entry when this destructor body ends; deleting them here as well
	 * (what the removed line did) would be a double free the moment a parent still had
	 * a child. */
	m_components.clear();
	m_children.clear();
}

const std::string & WpCore::ECS::Actor::GetName() const
{
	return m_name;
}

const std::string & WpCore::ECS::Actor::GetTag() const
{
	return m_tag;
}

void WpCore::ECS::Actor::SetName(const std::string & p_name)
{
	m_name = p_name;
}

void WpCore::ECS::Actor::SetTag(const std::string & p_tag)
{
	m_tag = p_tag;
}

void WpCore::ECS::Actor::SetActive(bool p_active)
{
	if (p_active != m_active)
	{
		RecursiveWasActiveUpdate();
		m_active = p_active;
		RecursiveActiveUpdate();
	}
}

bool WpCore::ECS::Actor::IsSelfActive() const
{
	return m_active;
}

bool WpCore::ECS::Actor::IsActive() const
{
	return m_active && (m_parent ? m_parent->IsActive() : true);
}

void WpCore::ECS::Actor::SetID(int64_t p_id)
{
	m_actorID = p_id;
}

void WpCore::ECS::Actor::SetGUID(uint64_t p_guid)
{
	if (m_guid == p_guid)
	{
		return;
	}

	m_guid = p_guid;
	++g_guidGeneration;
}

uint64_t WpCore::ECS::Actor::GetGUIDGeneration()
{
	return g_guidGeneration;
}

int64_t WpCore::ECS::Actor::GetID() const
{
	return m_actorID;
}

uint64_t WpCore::ECS::Actor::GetGUID() const
{
	return m_guid;
}

void WpCore::ECS::Actor::SetPrefabSource(const std::string& p_prefabSource)
{
	if (p_prefabSource == "?")
	{
		m_prefabSource.clear();
	}
	else
	{
		m_prefabSource = p_prefabSource;
	}
}

const std::string& WpCore::ECS::Actor::GetPrefabSource() const
{
	return m_prefabSource;
}

bool WpCore::ECS::Actor::HasPrefabSource() const
{
	return !m_prefabSource.empty();
}

void WpCore::ECS::Actor::SetPrefabNodeGUID(uint64_t p_prefabNodeGUID)
{
	m_prefabNodeGUID = p_prefabNodeGUID;
}

uint64_t WpCore::ECS::Actor::GetPrefabNodeGUID() const
{
	return m_prefabNodeGUID;
}

bool WpCore::ECS::Actor::HasPrefabNodeGUID() const
{
	return m_prefabNodeGUID != 0;
}

bool WpCore::ECS::Actor::IsPrefabInstance() const
{
	return HasPrefabSource();
}

const std::vector<WpCore::ECS::PrefabOverride>& WpCore::ECS::Actor::GetPrefabOverrides() const
{
	return m_prefabOverrides;
}

void WpCore::ECS::Actor::SetPrefabOverrides(std::vector<PrefabOverride> p_overrides)
{
	m_prefabOverrides = std::move(p_overrides);
	m_prefabOverridesTracked = true;
}

void WpCore::ECS::Actor::AddPrefabOverride(PrefabOverride p_override)
{
	for (auto& existing : m_prefabOverrides)
	{
		if (TargetsSameProperty(existing, p_override))
		{
			existing.value = std::move(p_override.value);
			existing.type = p_override.type;
			return;
		}
	}

	m_prefabOverrides.push_back(std::move(p_override));
}

void WpCore::ECS::Actor::ClearPrefabOverrides()
{
	m_prefabOverrides.clear();
	m_prefabOverridesTracked = true;
}

bool WpCore::ECS::Actor::HasPrefabOverrides() const
{
	return !m_prefabOverrides.empty();
}

bool WpCore::ECS::Actor::ArePrefabOverridesTracked() const
{
	return m_prefabOverridesTracked;
}

void WpCore::ECS::Actor::UnpackPrefab(bool p_recursive)
{
	SetPrefabSource({});
	SetPrefabNodeGUID(0);
	ClearPrefabOverrides();

	if (p_recursive)
	{
		for (auto* child : m_children)
		{
			child->UnpackPrefab(true);
		}
	}
}

void WpCore::ECS::Actor::SetParent(Actor& p_parent)
{
	if (&p_parent == this || IsDescendantOf(&p_parent))
	{
		WPLOG_ERROR(
			"Actor \"" + m_name + "\" cannot be parented to \"" + p_parent.GetName() +
			"\": this would create a cycle in the actor hierarchy."
		);

		return;
	}

	/* Already there: re-attaching would fire the two events again, recompute the transform
	 * and move the actor to the end of the parent's children, which reorders the hierarchy
	 * of every caller that reparents on a drag&drop that did not change anything */
	if (m_parent == &p_parent)
	{
		return;
	}

	DetachFromParent();

	/* Define the given parent as the new parent */
	m_parent = &p_parent;
	m_parentID = p_parent.m_actorID;
	transform.SetParent(p_parent.transform);

	/* Store the actor in the parent children list */
	p_parent.m_children.push_back(this);

	AttachEvent.Invoke(*this, p_parent);
}

void WpCore::ECS::Actor::DetachFromParent()
{
	/* No parent, nothing to break: firing the event here would tell every listener that an
	 * actor lost a parent it never had (the destructor of every root actor does this) */
	if (!m_parent)
	{
		m_parentID = 0;

		return;
	}

	DetachEvent.Invoke(*this);

	/* Remove the actor from the parent children list */
	m_parent->m_children.erase(std::remove_if(m_parent->m_children.begin(), m_parent->m_children.end(), [this](Actor* p_element)
	{
		return p_element == this;
	}));

	m_parent = nullptr;
	m_parentID = 0;

	transform.RemoveParent();
}

bool WpCore::ECS::Actor::IsDescendantOf(const Actor* p_actor) const
{
	const Actor* currentParentActor = m_parent;

	while (currentParentActor != nullptr)
	{
		if (currentParentActor == p_actor)
		{
			return true;
		}
		currentParentActor = currentParentActor->GetParent();
	}

	return false;
}

bool WpCore::ECS::Actor::HasParent() const
{
	return m_parent;
}

WpCore::ECS::Actor * WpCore::ECS::Actor::GetParent() const
{
	return m_parent;
}

int64_t WpCore::ECS::Actor::GetParentID() const
{
	/* The live link wins over the stored identity: the stored one is what a file said, the
	 * live one is what the hierarchy is. Reading it from the parent keeps serialization
	 * correct when an ID is reassigned (Clone, editor duplication) after the attach */
	return m_parent ? m_parent->m_actorID : m_parentID;
}

std::vector<WpCore::ECS::Actor*>& WpCore::ECS::Actor::GetChildren()
{
	return m_children;
}

const std::vector<WpCore::ECS::Actor*>& WpCore::ECS::Actor::GetChildren() const
{
	return m_children;
}

uint32_t WpCore::ECS::Actor::GetChildrenCount() const
{
	return static_cast<uint32_t>(m_children.size());
}

WpCore::ECS::Actor* WpCore::ECS::Actor::FindChild(const std::string& p_name, bool p_recursive) const
{
	for (auto child : m_children)
	{
		/* The mutable GetChildren() lets a caller insert anything; a null entry must not
		 * take the whole lookup down with it */
		if (child && child->GetName() == p_name)
		{
			return child;
		}
	}

	if (p_recursive)
	{
		for (auto child : m_children)
		{
			if (child)
			{
				if (auto found = child->FindChild(p_name, true); found)
				{
					return found;
				}
			}
		}
	}

	return nullptr;
}

void WpCore::ECS::Actor::MarkAsDestroy()
{
	if (m_destroyed)
	{
		return;
	}

	m_destroyed = true;

	for (auto child : m_children)
		child->MarkAsDestroy();
}

bool WpCore::ECS::Actor::IsAlive() const
{
	return !m_destroyed;
}

void WpCore::ECS::Actor::SetSleeping(bool p_sleeping)
{
	m_sleeping = p_sleeping;
}

WpCore::ECS::Actor::DispatchScope::DispatchScope(Actor& p_actor) :
	m_actor(p_actor)
{
	++m_actor.m_dispatchDepth;
}

WpCore::ECS::Actor::DispatchScope::~DispatchScope()
{
	if (--m_actor.m_dispatchDepth == 0)
	{
		m_actor.FlushPendingChanges();
	}
}

bool WpCore::ECS::Actor::IsDispatching() const
{
	return m_dispatchDepth > 0;
}

void WpCore::ECS::Actor::FlushPendingChanges()
{
	if (m_dispatchDepth > 0)
	{
		/* Still inside a dispatch: the queue is applied when the outermost one ends */
		return;
	}

	/* Additions are applied first. A component created and removed inside the same dispatch
	 * ends up in both queues: it is skipped here, so it never enters the lifecycle at all
	 * (its removal is a no-op for a component that never awaked), which is what a
	 * component that lived for less than one dispatch deserves: no OnAwake, no OnDestroy */
	auto componentsToWake = std::move(m_pendingComponentWake);
	m_pendingComponentWake.clear();

	for (auto& component : componentsToWake)
	{
		if (component && !component->m_pendingRemoval && OwnsComponent(*component) && component->m_enabled)
		{
			component->NotifyEnabled();
		}
	}

	auto behavioursToWake = std::move(m_pendingBehaviourWake);
	m_pendingBehaviourWake.clear();

	for (const auto& name : behavioursToWake)
	{
		if (std::find(m_pendingBehaviourRemoval.begin(), m_pendingBehaviourRemoval.end(), name) != m_pendingBehaviourRemoval.end())
		{
			continue;
		}

		if (auto* behaviour = GetBehaviour(name))
		{
			behaviour->NotifyEnabled();
		}
	}

	/* The queues are taken by value: applying a removal runs user code (OnDisable,
	 * OnDestroy, scripts) which is allowed to ask for another removal */
	auto components = std::move(m_pendingComponentRemoval);
	m_pendingComponentRemoval.clear();

	for (auto& component : components)
	{
		if (component)
		{
			RemoveComponentNow(*component);
		}
	}

	auto behaviours = std::move(m_pendingBehaviourRemoval);
	m_pendingBehaviourRemoval.clear();

	for (const auto& name : behaviours)
	{
		RemoveBehaviourNow(name);
	}
}

std::vector<WpCore::ECS::Components::Behaviour*> WpCore::ECS::Actor::BehaviourDispatchList(bool p_onlyAwaked)
{
	std::vector<Components::Behaviour*> dispatch;
	dispatch.reserve(m_behaviours.size());

	for (const auto& name : m_behavioursOrder)
	{
		/* A behaviour queued for removal no longer receives callbacks, and a behaviour that
		 * has not awaked yet (it was added during this dispatch) must not be updated before
		 * its OnAwake */
		if (std::find(m_pendingBehaviourRemoval.begin(), m_pendingBehaviourRemoval.end(), name) != m_pendingBehaviourRemoval.end())
		{
			continue;
		}

		if (auto it = m_behaviours.find(name); it != m_behaviours.end())
		{
			/* Per frame callbacks only reach behaviours that already awaked: a behaviour
			 * added during this dispatch enters its lifecycle when the dispatch ends.
			 * The lifecycle dispatches themselves must not filter, otherwise the very
			 * call that awakes a new behaviour would skip it. */
			if (!p_onlyAwaked || it->second.IsAwaked())
			{
				dispatch.push_back(&it->second);
			}
		}
	}

	/* A behaviour missing from the order list (it would be a bug, but the order list is
	 * exposed as a reference) is still dispatched, at the end, instead of being skipped */
	if (dispatch.size() != m_behaviours.size())
	{
		for (auto& [name, behaviour] : m_behaviours)
		{
			if (std::find(m_behavioursOrder.begin(), m_behavioursOrder.end(), name) == m_behavioursOrder.end())
			{
				dispatch.push_back(&behaviour);
			}
		}
	}

	return dispatch;
}

void WpCore::ECS::Actor::OnAwake()
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	m_awaked = true;

	for (auto& component : ComponentsSnapshot(m_components))
	{
		if (component->IsEnabled() && !component->IsPendingRemoval())
		{
			component->NotifyAwaked();
		}
	}

	for (auto* behaviour : BehaviourDispatchList(false))
	{
		behaviour->NotifyAwaked();
	}
}

void WpCore::ECS::Actor::OnStart()
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	m_started = true;

	for (auto& component : ComponentsSnapshot(m_components))
	{
		if (component->IsEnabled() && !component->IsPendingRemoval())
		{
			component->NotifyStarted();
		}
	}

	for (auto* behaviour : BehaviourDispatchList(false))
	{
		behaviour->NotifyStarted();
	}
}

void WpCore::ECS::Actor::OnEnable()
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (auto& component : ComponentsSnapshot(m_components))
	{
		if (component->IsEnabled() && !component->IsPendingRemoval())
		{
			component->NotifyEnabled();
		}
	}

	for (auto* behaviour : BehaviourDispatchList(false))
	{
		behaviour->NotifyEnabled();
	}
}

void WpCore::ECS::Actor::OnDisable()
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (auto& component : ComponentsSnapshot(m_components))
	{
		component->NotifyDisabled();
	}

	for (auto* behaviour : BehaviourDispatchList(false))
	{
		behaviour->NotifyDisabled();
	}
}

void WpCore::ECS::Actor::OnDestroy()
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (auto& component : ComponentsSnapshot(m_components))
	{
		component->NotifyDestroyed();
	}

	for (auto* behaviour : BehaviourDispatchList(false))
	{
		behaviour->NotifyDestroyed();
	}
}

/* The per frame dispatches are index based instead of iterator based, and take a
 * shared_ptr copy of the component before calling it: a callback is allowed to add
 * or remove components, which would invalidate an iterator and destroy the object
 * being called. Removing a component during the loop may skip one element of this
 * same frame (the vector shrinks under the index), which is preferable to undefined
 * behaviour and self corrects on the next frame. */
void WpCore::ECS::Actor::OnUpdate(float p_deltaTime)
{
	if (!IsActive())
	{
		return;
	}

	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnUpdate(p_deltaTime);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnUpdate(p_deltaTime);
	}
}

void WpCore::ECS::Actor::OnFixedUpdate(float p_deltaTime)
{
	if (!IsActive())
	{
		return;
	}

	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnFixedUpdate(p_deltaTime);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnFixedUpdate(p_deltaTime);
	}
}

void WpCore::ECS::Actor::OnLateUpdate(float p_deltaTime)
{
	if (!IsActive())
	{
		return;
	}

	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnLateUpdate(p_deltaTime);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnLateUpdate(p_deltaTime);
	}
}

void WpCore::ECS::Actor::OnCollisionEnter(Components::CPhysicalObject& p_otherObject)
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnCollisionEnter(p_otherObject);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnCollisionEnter(p_otherObject);
	}
}

void WpCore::ECS::Actor::OnCollisionStay(Components::CPhysicalObject& p_otherObject)
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnCollisionStay(p_otherObject);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnCollisionStay(p_otherObject);
	}
}

void WpCore::ECS::Actor::OnCollisionExit(Components::CPhysicalObject& p_otherObject)
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnCollisionExit(p_otherObject);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnCollisionExit(p_otherObject);
	}
}

void WpCore::ECS::Actor::OnContactEnter(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnContactEnter(p_otherObject, p_contact);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnContactEnter(p_otherObject, p_contact);
	}
}

void WpCore::ECS::Actor::OnContactStay(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnContactStay(p_otherObject, p_contact);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnContactStay(p_otherObject, p_contact);
	}
}

void WpCore::ECS::Actor::OnContactExit(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnContactExit(p_otherObject, p_contact);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnContactExit(p_otherObject, p_contact);
	}
}

void WpCore::ECS::Actor::OnTriggerEnter(Components::CPhysicalObject& p_otherObject)
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnTriggerEnter(p_otherObject);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnTriggerEnter(p_otherObject);
	}
}

void WpCore::ECS::Actor::OnTriggerStay(Components::CPhysicalObject& p_otherObject)
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnTriggerStay(p_otherObject);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnTriggerStay(p_otherObject);
	}
}

void WpCore::ECS::Actor::OnTriggerExit(Components::CPhysicalObject& p_otherObject)
{
	/* Removals asked for by a callback are queued and applied when this ends */
	DispatchScope dispatchScope(*this);

	for (std::size_t i = 0; i < m_components.size(); ++i)
	{
		const auto component = m_components[i];

		if (component && component->IsEnabled() && !component->IsPendingRemoval() && component->IsAwaked())
		{
			component->OnTriggerExit(p_otherObject);
		}
	}

	for (auto* behaviour : BehaviourDispatchList(true))
	{
		behaviour->OnTriggerExit(p_otherObject);
	}
}

bool WpCore::ECS::Actor::RemoveComponent(WpCore::ECS::Components::AComponent& p_component)
{
	if (m_dispatchDepth > 0)
	{
		/* The actor is walking over its own components (or behaviours) right now:
		 * destroying one of them here would pull the object out from under the dispatch.
		 * The removal is queued, the component stops receiving callbacks immediately and
		 * is removed when the outermost dispatch ends (see FlushPendingChanges). */
		for (auto& component : m_components)
		{
			if (component.get() != &p_component)
			{
				continue;
			}

			if (!component->m_pendingRemoval)
			{
				component->m_pendingRemoval = true;
				m_pendingComponentRemoval.push_back(component);
			}

			return true;
		}

		WPLOG_WARNING("Actor \"" + m_name + "\": cannot remove a component that does not belong to this actor.");
		return false;
	}

	return RemoveComponentNow(p_component);
}

bool WpCore::ECS::Actor::RemoveComponentNow(WpCore::ECS::Components::AComponent& p_component)
{
	/* The transform is the anchor of the actor: every actor has exactly one and the
	 * whole hierarchy (parenting, world transform, renderer descriptors) is built on
	 * top of it. Removing it is refused here as well as in the typed overload. */
	if (&p_component == &transform)
	{
		WPLOG_WARNING("Actor \"" + m_name + "\": the CTransform component cannot be removed.");
		return false;
	}

	for (auto it = m_components.begin(); it != m_components.end(); ++it)
	{
		if (it->get() == &p_component)
		{
			/* End the lifecycle before the component leaves the actor: OnDisable and
			 * OnDestroy, exactly once (the destructor is idempotent). The event fires
			 * while the component is still valid, which is what the scene needs to drop
			 * it from its fast access lists. */
			p_component.NotifyDestroyed();

			ComponentRemovedEvent.Invoke(p_component);
			m_components.erase(it);
			return true;
		}
	}

	return false;
}

std::vector<std::shared_ptr<WpCore::ECS::Components::AComponent>>& WpCore::ECS::Actor::GetComponents()
{
	return m_components;
}

WpCore::ECS::Components::AComponent* WpCore::ECS::Actor::GetComponentByTypeName(const std::string& p_typeName) const
{
	for (const auto& component : m_components)
	{
		if (component && component->GetTypeName() == p_typeName)
		{
			return component.get();
		}
	}

	return nullptr;
}

void WpCore::ECS::Actor::SetComponentEnabled(Components::AComponent& p_component, bool p_enabled)
{
	if (!OwnsComponent(p_component))
	{
		WPLOG_WARNING("Actor \"" + m_name + "\": cannot toggle a component that does not belong to this actor.");
		return;
	}

	if (p_component.m_enabled == p_enabled)
	{
		return;
	}

	p_component.m_enabled = p_enabled;

	if (!m_playing || m_sleeping || !IsActive())
	{
		/* Outside of play mode the flag is only stored: the component enters (or leaves)
		 * its lifecycle when the actor is started or enabled again */
		return;
	}

	if (p_enabled)
	{
		/* OnAwake and OnStart run at most once, OnEnable on every transition */
		p_component.NotifyEnabled();
	}
	else
	{
		p_component.NotifyDisabled();
	}
}

bool WpCore::ECS::Actor::IsComponentEnabled(const Components::AComponent& p_component) const
{
	/* Asking an actor about a component that is not its own used to answer with the raw
	 * flag of that component, which made the ownership check of SetComponentEnabled look
	 * inconsistent (get said yes, set said "not mine") */
	return OwnsComponent(p_component) && p_component.m_enabled;
}

size_t WpCore::ECS::Actor::GetComponentCount() const
{
	return m_components.size();
}

void WpCore::ECS::Actor::ForEachComponent(const std::function<void(Components::AComponent&)>& p_callback) const
{
	if (!p_callback)
	{
		return;
	}

	for (auto& component : ComponentsSnapshot(m_components))
	{
		p_callback(*component);
	}
}

const std::vector<std::shared_ptr<WpCore::ECS::Components::AComponent>>& WpCore::ECS::Actor::GetComponents() const
{
	return m_components;
}

bool WpCore::ECS::Actor::OwnsComponent(const Components::AComponent& p_component) const
{
	return std::any_of(m_components.begin(), m_components.end(), [&p_component](const std::shared_ptr<Components::AComponent>& p_element)
	{
		return p_element.get() == &p_component;
	});
}

void WpCore::ECS::Actor::ForEachChildRecursive(const std::function<void(Actor&)>& p_callback)
{
	for (auto* child : m_children)
	{
		if (!child)
		{
			continue;
		}

		if (p_callback)
		{
			p_callback(*child);
		}

		child->ForEachChildRecursive(p_callback);
	}
}

WpCore::ECS::Actor* WpCore::ECS::Actor::Clone(int64_t p_newActorID) const
{
	tinyxml2::XMLDocument document;

	auto* root = document.NewElement("root");
	document.InsertFirstChild(root);

	const_cast<Actor*>(this)->OnSerialize(document, root);

	const auto* actorNode = root->FirstChildElement("actor");

	if (!actorNode)
	{
		WPLOG_ERROR("Failed to clone actor \"" + m_name + "\": serialization failed.");
		return nullptr;
	}

	auto* clone = new Actor(p_newActorID, m_name, m_tag, m_playing);
	clone->OnDeserialize(document, const_cast<tinyxml2::XMLElement*>(actorNode));

	clone->DetachFromParent();
	clone->SetID(p_newActorID);
	clone->SetGUID(WpTools::Utils::GenerateGUID());
	clone->SetName(m_name);

	return clone;
}

WpCore::ECS::Components::Behaviour & WpCore::ECS::Actor::AddBehaviour(const std::string & p_name)
{
	const bool inserted = m_behaviours.try_emplace(p_name, *this, p_name).second;
	Components::Behaviour& newInstance = m_behaviours.at(p_name);

	if (inserted)
	{
		m_behavioursOrder.push_back(p_name);
		BehaviourAddedEvent.Invoke(newInstance);

		if (m_playing && !m_sleeping && IsActive())
		{
			if (IsDispatching())
			{
				/* Same as a component added from inside a callback: it exists and can be used,
				 * but it enters its lifecycle when the dispatch ends */
				m_pendingBehaviourWake.push_back(p_name);
			}
			else
			{
				/* OnAwake -> OnEnable -> OnStart, each of them at most once */
				newInstance.NotifyEnabled();
			}
		}
	}

	return newInstance;
}

bool WpCore::ECS::Actor::RemoveBehaviour(Components::Behaviour& p_behaviour)
{
	bool found = false;

	for (auto& [name, behaviour] : m_behaviours)
	{
		if (&behaviour == &p_behaviour)
		{
			found = true;
			break;
		}
	}

	if (found)
		return RemoveBehaviour(p_behaviour.name);
	else
		return false;
}

bool WpCore::ECS::Actor::RemoveBehaviour(const std::string & p_name)
{
	if (m_dispatchDepth > 0)
	{
		/* Same reason as RemoveComponent: the behaviour list is being walked. The name is
		 * queued, the behaviour stops receiving callbacks immediately and the removal
		 * (OnDisable, OnDestroy, script release) runs when the dispatch ends. */
		if (!GetBehaviour(p_name))
		{
			return false;
		}

		if (std::find(m_pendingBehaviourRemoval.begin(), m_pendingBehaviourRemoval.end(), p_name) == m_pendingBehaviourRemoval.end())
		{
			m_pendingBehaviourRemoval.push_back(p_name);
		}

		return true;
	}

	return RemoveBehaviourNow(p_name);
}

bool WpCore::ECS::Actor::RemoveBehaviourNow(const std::string & p_name)
{
	Components::Behaviour* found = GetBehaviour(p_name);
	if (found)
	{
		const std::string nameCopy = p_name;

		/* A behaviour is a component: it leaves its lifecycle (OnDisable, then
		 * OnDestroy) before it disappears. Without this a removed behaviour kept its
		 * script loaded until the destructor of the map entry ran. */
		found->NotifyDestroyed();

		BehaviourRemovedEvent.Invoke(*found);
		m_behaviours.erase(p_name);
		auto it = std::find(m_behavioursOrder.begin(), m_behavioursOrder.end(), nameCopy);
		if (it != m_behavioursOrder.end())
			m_behavioursOrder.erase(it);
		return true;
	}
	else
	{
		return false;
	}
}

bool WpCore::ECS::Actor::RenameBehaviour(const std::string& p_previousName, const std::string& p_newName)
{
	if (p_previousName == p_newName)
	{
		return true;
	}

	if (p_newName.empty())
	{
		WPLOG_WARNING("Actor \"" + m_name + "\": a behaviour cannot be renamed to an empty name.");
		return false;
	}

	if (m_behaviours.find(p_newName) != m_behaviours.end())
	{
		/* Two behaviours with the same name would collide in the map: one of them would
		 * be destroyed and the order list would end with the name twice */
		WPLOG_WARNING("Actor \"" + m_name + "\": a behaviour named \"" + p_newName + "\" already exists.");
		return false;
	}

	auto orderIt = std::find(m_behavioursOrder.begin(), m_behavioursOrder.end(), p_previousName);
	if (orderIt == m_behavioursOrder.end())
	{
		return false;
	}

	Components::Behaviour* previous = GetBehaviour(p_previousName);
	if (!previous)
	{
		return false;
	}

	/* A behaviour name is the path of its script, and the script engine keys its
	 * behaviours by it (Behaviour::Behaviour registers itself, ~Behaviour unregisters):
	 * renaming therefore has to build a new Behaviour so the new script is compiled and
	 * the old one is released, it is not a cosmetic label change. What the old code got
	 * wrong was only the bookkeeping around it, handled above: renaming onto an existing
	 * name used to silently destroy one of the two and leave the order list with the name
	 * twice. What must survive the recreation is the lifecycle: the new instance enters it
	 * through the same transition as any other component. */
	BehaviourRemovedEvent.Invoke(*previous);
	m_behaviours.erase(p_previousName);

	*orderIt = p_newName;

	/* Built in place instead of through AddBehaviour: the name is already in the order
	 * list (same position), which is exactly what the rename must preserve */
	m_behaviours.try_emplace(p_newName, *this, p_newName);

	Components::Behaviour& newInstance = m_behaviours.at(p_newName);
	BehaviourAddedEvent.Invoke(newInstance);

	if (m_playing && !m_sleeping && IsActive())
	{
		newInstance.NotifyEnabled();
	}

	return true;
}

WpCore::ECS::Components::Behaviour* WpCore::ECS::Actor::GetBehaviour(const std::string& p_name)
{
	if (auto result = m_behaviours.find(p_name); result != m_behaviours.end())
		return &result->second;
	else
		return nullptr;
}

std::unordered_map<std::string, WpCore::ECS::Components::Behaviour>& WpCore::ECS::Actor::GetBehaviours()
{
	return m_behaviours;
}

std::vector<std::string>& WpCore::ECS::Actor::GetBehavioursOrder()
{
	return m_behavioursOrder;
}

void WpCore::ECS::Actor::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_actorsRoot)
{
	tinyxml2::XMLNode* actorNode = p_doc.NewElement("actor");
	p_actorsRoot->InsertEndChild(actorNode);

	WpCore::Helpers::Serializer::SerializeString(p_doc, actorNode, "name", m_name);
	WpCore::Helpers::Serializer::SerializeString(p_doc, actorNode, "tag", m_tag);
	WpCore::Helpers::Serializer::SerializeBoolean(p_doc, actorNode, "active", m_active);
	WpCore::Helpers::Serializer::SerializeInt64(p_doc, actorNode, "id", m_actorID);
	WpCore::Helpers::Serializer::SerializeUInt64(p_doc, actorNode, "guid", m_guid);
	WpCore::Helpers::Serializer::SerializeString(p_doc, actorNode, "prefab_source", m_prefabSource);
	WpCore::Helpers::Serializer::SerializeUInt64(p_doc, actorNode, "prefab_node_guid", m_prefabNodeGUID);
	WpCore::Helpers::Serializer::SerializeInt64(p_doc, actorNode, "parent", m_parentID);

	SerializePrefabOverrides(m_prefabOverrides, p_doc, *actorNode, IsPrefabInstance());

	tinyxml2::XMLNode* componentsNode = p_doc.NewElement("components");
	actorNode->InsertEndChild(componentsNode);

	for (auto& component : m_components)
	{
		/* Current component root */
		tinyxml2::XMLNode* componentNode = p_doc.NewElement("component");
		componentsNode->InsertEndChild(componentNode);

		/* Component type */
		WpCore::Helpers::Serializer::SerializeString(p_doc, componentNode, "type", component->GetTypeName());

		/* Enabled state: a component disabled in the editor has to still be disabled
		 * after the scene is saved and loaded again */
		WpCore::Helpers::Serializer::SerializeBoolean(p_doc, componentNode, "enabled", component->IsEnabled());

		/* Data node (Will be passed to the component) */
		tinyxml2::XMLElement* data = p_doc.NewElement("data");
		componentNode->InsertEndChild(data);

		/* Data serialization of the component */
		component->OnSerialize(p_doc, data);
	}

	tinyxml2::XMLNode* behavioursNode = p_doc.NewElement("behaviours");
	actorNode->InsertEndChild(behavioursNode);

	for (auto& name : m_behavioursOrder)
	{
		auto it = m_behaviours.find(name);
		if (it == m_behaviours.end()) continue;
		auto& behaviour = it->second;

		/* Current behaviour root */
		tinyxml2::XMLNode* behaviourNode = p_doc.NewElement("behaviour");
		behavioursNode->InsertEndChild(behaviourNode);

		/* Behaviour type */
		WpCore::Helpers::Serializer::SerializeString(p_doc, behaviourNode, "type", name);

		/* Data node (Will be passed to the behaviour) */
		tinyxml2::XMLElement* data = p_doc.NewElement("data");
		behaviourNode->InsertEndChild(data);

		/* Data serialization of the behaviour */
		behaviour.OnSerialize(p_doc, data);
	}
}

void WpCore::ECS::Actor::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_actorsRoot)
{
	WpCore::Helpers::Serializer::DeserializeString(p_doc, p_actorsRoot, "name", m_name);
	WpCore::Helpers::Serializer::DeserializeString(p_doc, p_actorsRoot, "tag", m_tag);
	WpCore::Helpers::Serializer::DeserializeBoolean(p_doc, p_actorsRoot, "active", m_active);
	WpCore::Helpers::Serializer::DeserializeInt64(p_doc, p_actorsRoot, "id", m_actorID);
	uint64_t deserializedGUID = m_guid;
	WpCore::Helpers::Serializer::DeserializeUInt64(p_doc, p_actorsRoot, "guid", deserializedGUID);

	/* Through SetGUID: the scene index that resolves actors by GUID has to know that a
	 * fresh actor just received the GUID stored in the file. A scene that does not carry
	 * one (0) keeps the GUID the actor was created with instead of losing its identity. */
	if (deserializedGUID != 0)
	{
		SetGUID(deserializedGUID);
	}
	std::string prefabSource;
	WpCore::Helpers::Serializer::DeserializeString(p_doc, p_actorsRoot, "prefab_source", prefabSource);
	SetPrefabSource(prefabSource);
	uint64_t prefabNodeGUID = 0;
	WpCore::Helpers::Serializer::DeserializeUInt64(p_doc, p_actorsRoot, "prefab_node_guid", prefabNodeGUID);
	SetPrefabNodeGUID(prefabNodeGUID);
	WpCore::Helpers::Serializer::DeserializeInt64(p_doc, p_actorsRoot, "parent", m_parentID);

	{
		bool overridesWerePresent = false;
		m_prefabOverrides = DeserializePrefabOverrides(*p_actorsRoot, &overridesWerePresent);

		if (overridesWerePresent)
		{
			m_prefabOverridesTracked = true;
		}
	}

	/* Components are created through the component registry, which makes the format extensible:
	   a component type that is not registered is reported and ignored instead of corrupting the actor. */
	{
		tinyxml2::XMLNode* componentsRoot = p_actorsRoot->FirstChildElement("components");

		if (componentsRoot)
		{
			for (auto* currentComponent = componentsRoot->FirstChildElement("component");
				currentComponent;
				currentComponent = currentComponent->NextSiblingElement("component"))
			{
				const auto* typeElement = currentComponent->FirstChildElement("type");

				if (!typeElement || !typeElement->GetText())
				{
					WPLOG_WARNING("Actor \"" + m_name + "\": a component without a type was ignored.");
					continue;
				}

				const std::string componentType = typeElement->GetText();
				Components::AComponent* component = GetComponentByTypeName(componentType);

				if (!component)
				{
					component = ComponentRegistry::Create(componentType, *this);
				}

				if (!component)
				{
					WPLOG_WARNING("Actor \"" + m_name + "\": unknown component type \"" + componentType + "\" was ignored.");
					continue;
				}

				if (const auto* data = currentComponent->FirstChildElement("data"))
				{
					component->OnDeserialize(p_doc, const_cast<tinyxml2::XMLElement*>(data));
				}

				/* Scenes saved before the flag existed keep the component enabled: the
				 * out-parameter overload only writes when the node is present */
				bool enabled = component->IsEnabled();
				WpCore::Helpers::Serializer::DeserializeBoolean(p_doc, currentComponent, "enabled", enabled);
				component->m_enabled = enabled;
			}
		}
	}

	{
		tinyxml2::XMLNode* behavioursRoot = p_actorsRoot->FirstChildElement("behaviours");

		if (behavioursRoot)
		{
			for (auto* currentBehaviour = behavioursRoot->FirstChildElement("behaviour");
				currentBehaviour;
				currentBehaviour = currentBehaviour->NextSiblingElement("behaviour"))
			{
				const auto* typeElement = currentBehaviour->FirstChildElement("type");

				if (!typeElement || !typeElement->GetText())
				{
					WPLOG_WARNING("Actor \"" + m_name + "\": a behaviour without a type was ignored.");
					continue;
				}

				auto& behaviour = AddBehaviour(typeElement->GetText());

				if (const auto* data = currentBehaviour->FirstChildElement("data"))
				{
					behaviour.OnDeserialize(p_doc, const_cast<tinyxml2::XMLElement*>(data));
				}
			}
		}
	}
}

void WpCore::ECS::Actor::RecursiveActiveUpdate()
{
	bool isActive = IsActive();

	if (!m_sleeping)
	{
		if (!m_wasActive && isActive)
		{
			if (!m_awaked)
				OnAwake();

			OnEnable();

			if (!m_started)
				OnStart();
		}

		if (m_wasActive && !isActive)
			OnDisable();
	}

	for (auto child : m_children)
		child->RecursiveActiveUpdate();
}

void WpCore::ECS::Actor::RecursiveWasActiveUpdate()
{
	m_wasActive = IsActive();
	for (auto child : m_children)
		child->RecursiveWasActiveUpdate();
}
