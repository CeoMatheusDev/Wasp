/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <format>
#include <functional>
#include <optional>
#include <string>

#include <tinyxml2.h>
#include <tracy/Tracy.hpp>

#include <WpDebug/Assertion.h>
#include <WpDebug/Logger.h>
#include <WpCore/ECS/Components/CAmbientSphereLight.h>
#include <WpCore/ECS/Components/CDirectionalLight.h>
#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/ResourceManagement/MaterialManager.h>
#include <WpCore/ResourceManagement/ModelManager.h>
#include <WpCore/SceneSystem/PrefabOperations.h>
#include <WpCore/SceneSystem/Scene.h>
#include <WpTools/Utils/PathParser.h>

WpCore::SceneSystem::Scene::Scene(
	const std::filesystem::path& p_projectAssetsPath,
	const std::filesystem::path& p_engineAssetsPath
) :
	m_projectAssetsPath(p_projectAssetsPath),
	m_engineAssetsPath(p_engineAssetsPath)
{

}

WpCore::SceneSystem::Scene::~Scene()
{
	std::for_each(m_actors.begin(), m_actors.end(), [](WpCore::ECS::Actor* element)
	{ 
		delete element;
	});

	m_actors.clear();
}

void WpCore::SceneSystem::Scene::AddDefaultCamera()
{
	auto& camera = CreateActor("Main Camera");
	camera.AddComponent<ECS::Components::CCamera>();
	camera.transform.SetLocalPosition({ 0.0f, 3.0f, 8.0f });
	camera.transform.SetLocalRotation(WpMaths::FQuaternion({ 20.0f, 180.0f, 0.0f }));
}

void WpCore::SceneSystem::Scene::AddDefaultLights()
{
	auto& directionalLight = CreateActor("Directional Light");
	directionalLight.AddComponent<ECS::Components::CDirectionalLight>().SetIntensity(1.0f);
	directionalLight.transform.SetLocalPosition({ 0.0f, 10.0f, 0.0f });
	directionalLight.transform.SetLocalRotation(WpMaths::FQuaternion({ 120.0f, -40.0f, 0.0f }));
}

void WpCore::SceneSystem::Scene::AddDefaultReflections()
{
	auto& reflectionProbe = CreateActor("Reflection Probe");
	reflectionProbe.AddComponent<ECS::Components::CReflectionProbe>();
	reflectionProbe.transform.SetLocalPosition({ 0.0f, 3.0f, 0.0f });
}

void WpCore::SceneSystem::Scene::AddDefaultPostProcessStack()
{
	auto& postProcessStack = CreateActor("Post Process Stack");
	postProcessStack.AddComponent<ECS::Components::CPostProcessStack>();
}

void WpCore::SceneSystem::Scene::AddDefaultSkysphere()
{
	auto& skysphere = CreateActor("Skysphere");
	auto& materialRenderer = skysphere.AddComponent<ECS::Components::CMaterialRenderer>();
	auto& modelRenderer = skysphere.AddComponent<ECS::Components::CModelRenderer>();
	modelRenderer.SetFrustumBehaviour(ECS::Components::CModelRenderer::EFrustumBehaviour::DISABLED);

	auto skysphereMaterial = Global::ServiceLocator::Get<ResourceManagement::MaterialManager>().GetResource(":Materials\\Skysphere.wpmat");
	auto sphereModel = Global::ServiceLocator::Get<ResourceManagement::ModelManager>().GetResource(":Models\\Sphere.fbx");
	
	if (skysphereMaterial)
	{
		materialRenderer.SetMaterialAtIndex(0, *skysphereMaterial);
	}

	if (sphereModel)
	{
		modelRenderer.SetModel(sphereModel);
	}
}

void WpCore::SceneSystem::Scene::AddDefaultAtmosphere()
{
	auto& atmosphere = CreateActor("Atmosphere");
	auto& materialRenderer = atmosphere.AddComponent<ECS::Components::CMaterialRenderer>();
	auto& modelRenderer = atmosphere.AddComponent<ECS::Components::CModelRenderer>();
	modelRenderer.SetFrustumBehaviour(ECS::Components::CModelRenderer::EFrustumBehaviour::DISABLED);

	auto atmosphereMaterial = Global::ServiceLocator::Get<ResourceManagement::MaterialManager>().GetResource(":Materials\\Atmosphere.wpmat");
	auto sphereModel = Global::ServiceLocator::Get<ResourceManagement::ModelManager>().GetResource(":Models\\Sphere.fbx");

	if (atmosphereMaterial)
	{
		materialRenderer.SetMaterialAtIndex(0, *atmosphereMaterial);
	}

	if (sphereModel)
	{
		modelRenderer.SetModel(sphereModel);
	}
}

void WpCore::SceneSystem::Scene::Play()
{
	if (m_isPlaying)
	{
		return;
	}

	m_isPlaying = true;
	m_paused = false;

	/* Wake up actors to allow them to react to OnEnable, OnDisable and OnDestroy, */
	/* Iterate over a copy to prevent iterator invalidation if CreateActor is called during callbacks */
	auto actors = m_actors;

	for (auto* actor : actors)
	{
		if (actor && actor->IsAlive())
		{
			actor->SetSleeping(false);
		}
	}

	std::for_each(actors.begin(), actors.end(), [](ECS::Actor * p_element) { if (p_element && p_element->IsAlive() && p_element->IsActive()) p_element->OnAwake(); });
	std::for_each(actors.begin(), actors.end(), [](ECS::Actor * p_element) { if (p_element && p_element->IsAlive() && p_element->IsActive()) p_element->OnEnable(); });
	std::for_each(actors.begin(), actors.end(), [](ECS::Actor * p_element) { if (p_element && p_element->IsAlive() && p_element->IsActive()) p_element->OnStart(); });
}

void WpCore::SceneSystem::Scene::Stop()
{
	if (!m_isPlaying && !m_paused)
	{
		return;
	}

	m_isPlaying = false;
	m_paused = false;

	/* Actors are not deleted: leaving play mode restores the scene the host authored. The
	 * lifecycle has to be closed properly though, disable before sleeping, so the next
	 * Play() can enable them again */
	auto actors = m_actors;

	for (auto* actor : actors)
	{
		if (actor && actor->IsAlive())
		{
			actor->OnDisable();
		}
	}

	for (auto* actor : actors)
	{
		if (actor && actor->IsAlive())
		{
			actor->SetSleeping(true);
		}
	}
}

void WpCore::SceneSystem::Scene::Pause()
{
	m_paused = m_isPlaying;
}

void WpCore::SceneSystem::Scene::Resume()
{
	m_paused = false;
}

bool WpCore::SceneSystem::Scene::IsPlaying() const
{
	return m_isPlaying;
}

bool WpCore::SceneSystem::Scene::IsPaused() const
{
	return m_paused;
}

void WpCore::SceneSystem::Scene::Update(float p_deltaTime)
{
	ZoneScoped;

	/* A paused scene does not tick, and neither does one that was never played: the host
	 * decides when the scene is running (Play/Stop/Pause), the dispatches only obey */
	if (!m_isPlaying || m_paused)
	{
		return;
	}

	/* Iterating a copy keeps the loop valid if a callback creates an actor; actors marked
	 * for destruction are skipped so the ones already on their way out do not get one more
	 * tick than the frame they were destroyed in */
	auto actors = m_actors;
	std::for_each(actors.begin(), actors.end(), [p_deltaTime](ECS::Actor* p_actor)
	{
		if (p_actor && p_actor->IsAlive())
		{
			p_actor->OnUpdate(p_deltaTime);
		}
	});
}

void WpCore::SceneSystem::Scene::FixedUpdate(float p_deltaTime)
{
	ZoneScoped;

	/* A paused scene does not tick, and neither does one that was never played: the host
	 * decides when the scene is running (Play/Stop/Pause), the dispatches only obey */
	if (!m_isPlaying || m_paused)
	{
		return;
	}

	/* Iterating a copy keeps the loop valid if a callback creates an actor; actors marked
	 * for destruction are skipped so the ones already on their way out do not get one more
	 * tick than the frame they were destroyed in */
	auto actors = m_actors;
	std::for_each(actors.begin(), actors.end(), [p_deltaTime](ECS::Actor* p_actor)
	{
		if (p_actor && p_actor->IsAlive())
		{
			p_actor->OnFixedUpdate(p_deltaTime);
		}
	});
}

void WpCore::SceneSystem::Scene::LateUpdate(float p_deltaTime)
{
	ZoneScoped;

	/* A paused scene does not tick, and neither does one that was never played: the host
	 * decides when the scene is running (Play/Stop/Pause), the dispatches only obey */
	if (!m_isPlaying || m_paused)
	{
		return;
	}

	/* Iterating a copy keeps the loop valid if a callback creates an actor; actors marked
	 * for destruction are skipped so the ones already on their way out do not get one more
	 * tick than the frame they were destroyed in */
	auto actors = m_actors;
	std::for_each(actors.begin(), actors.end(), [p_deltaTime](ECS::Actor* p_actor)
	{
		if (p_actor && p_actor->IsAlive())
		{
			p_actor->OnLateUpdate(p_deltaTime);
		}
	});
}

WpCore::ECS::Actor& WpCore::SceneSystem::Scene::CreateActor()
{
	return CreateActor("New Actor");
}

WpCore::ECS::Actor& WpCore::SceneSystem::Scene::CreateActor(const std::string& p_name, const std::string& p_tag)
{
	m_actors.push_back(new WpCore::ECS::Actor(m_availableID++, p_name, p_tag, m_isPlaying));
	ECS::Actor& instance = *m_actors.back();
	InvalidateGUIDIndex();
	instance.ComponentAddedEvent	+= std::bind(&Scene::OnComponentAdded, this, std::placeholders::_1);
	instance.ComponentRemovedEvent	+= std::bind(&Scene::OnComponentRemoved, this, std::placeholders::_1);
	if (m_batchActorCreation)
	{
		m_batchCreatedActors.push_back(instance.GetGUID());
	}
	else if (m_isPlaying)
	{
		instance.SetSleeping(false);
		if (instance.IsActive())
		{
			instance.OnAwake();
			instance.OnEnable();
			instance.OnStart();
		}
	}
	return instance;
}

std::filesystem::path WpCore::SceneSystem::Scene::GetRealAssetPath(const std::string& p_path) const
{
	return WpTools::Utils::PathParser::GetRealPath(
		std::filesystem::path{ p_path },
		m_engineAssetsPath,
		m_projectAssetsPath
	);
}

void WpCore::SceneSystem::Scene::BeginBatchActorCreation()
{
	WPASSERT(!m_batchActorCreation, "Cannot begin an actor creation batch while another one is still active.");
	m_batchActorCreation = true;
	m_batchCreatedActors.clear();
}

void WpCore::SceneSystem::Scene::EndBatchActorCreation(bool p_startCreatedActors)
{
	WPASSERT(m_batchActorCreation, "No active actor creation batch to end.");

	std::vector<uint64_t> actorGuids;
	actorGuids.swap(m_batchCreatedActors);
	m_batchActorCreation = false;

	if (!p_startCreatedActors || !m_isPlaying)
	{
		return;
	}

	/* Resolve once, dropping the actors that no longer exist: a scene actor created during
	 * the batch can be marked as destroyed (and collected) before the batch closes */
	std::vector<ECS::Actor*> actors;
	actors.reserve(actorGuids.size());

	for (auto guid : actorGuids)
	{
		if (auto* actor = FindActorByGUID(guid))
		{
			actors.push_back(actor);
		}
	}

	for (auto* actor : actors)
	{
		actor->SetSleeping(false);
	}

	for (auto* actor : actors)
	{
		if (actor->IsActive())
		{
			actor->OnAwake();
		}
	}

	for (auto* actor : actors)
	{
		if (actor->IsActive())
		{
			actor->OnEnable();
		}
	}

	for (auto* actor : actors)
	{
		if (actor->IsActive())
		{
			actor->OnStart();
		}
	}
}

WpCore::ECS::Actor* WpCore::SceneSystem::Scene::InstantiatePrefab(const std::string& p_prefabPath)
{
	return InstantiatePrefabInternal(p_prefabPath, std::nullopt);
}

WpCore::ECS::Actor* WpCore::SceneSystem::Scene::InstantiatePrefab(const std::string& p_prefabPath, ECS::Actor& p_parent)
{
	return InstantiatePrefabInternal(p_prefabPath, p_parent);
}

WpCore::ECS::Actor* WpCore::SceneSystem::Scene::InstantiatePrefabInternal(
	const std::string& p_prefabPath,
	WpTools::Utils::OptRef<ECS::Actor> p_parent)
{
	using EFileType = WpTools::Utils::PathParser::EFileType;

	if (p_prefabPath.empty())
	{
		WPLOG_ERROR("Failed to instantiate prefab: no prefab selected.");
		return nullptr;
	}

	if (WpTools::Utils::PathParser::GetFileType(p_prefabPath) != EFileType::PREFAB)
	{
		WPLOG_ERROR("Failed to instantiate prefab: \"" + p_prefabPath + "\" is not a prefab.");
		return nullptr;
	}

	const std::filesystem::path realPath = GetRealAssetPath(p_prefabPath);
	BeginBatchActorCreation();

	auto* instantiatedRoot = PrefabOperations::InstantiateFromFile(
		realPath,
		[this]() -> ECS::Actor&
		{
			return CreateActor();
		}
	);

	if (!instantiatedRoot)
	{
		EndBatchActorCreation(false);
		WPLOG_ERROR("Failed to instantiate prefab from: " + realPath.string());
		return nullptr;
	}
	/* The batch (and any lifecycle callback it runs) is allowed to destroy the root it just
	 * created, so the pointer is resolved again by GUID when the batch closes, instead of
	 * being returned while the actor is no longer part of the scene */
	const uint64_t rootGuid = instantiatedRoot->GetGUID();

	PrefabOperations::SetRootPrefabSourceAndNormalizeChildren(
		*instantiatedRoot,
		WpTools::Utils::PathParser::MakeNonWindowsStyle(std::filesystem::path{ p_prefabPath }.generic_string())
	);

	const std::string prefabName = realPath.stem().string();
	if (!prefabName.empty())
	{
		instantiatedRoot->SetName(prefabName);
	}

	if (p_parent)
	{
		instantiatedRoot->SetParent(p_parent.value());
	}

	EndBatchActorCreation(true);

	return FindActorByGUID(rootGuid);
}

WpCore::ECS::Actor* WpCore::SceneSystem::Scene::DuplicateActor(ECS::Actor& p_source)
{
	const std::function<ECS::Actor*(ECS::Actor&, ECS::Actor*)> duplicate = [&](ECS::Actor& p_actor, ECS::Actor* p_parent) -> ECS::Actor*
	{
		auto& copy = CreateActor(p_actor.GetName(), p_actor.GetTag());

		/* Components, behaviours and overrides are copied through the serialization layer,
		   which guarantees that a duplicated actor is exactly equivalent to its source. */
		PrefabOperations::ApplySnapshot(copy, PrefabOperations::SnapshotActor(p_actor));

		copy.SetName(p_actor.GetName());
		copy.SetTag(p_actor.GetTag());
		copy.SetActive(p_actor.IsSelfActive());
		copy.SetPrefabSource(p_actor.GetPrefabSource());
		copy.SetPrefabNodeGUID(p_actor.GetPrefabNodeGUID());
		copy.SetPrefabOverrides(p_actor.GetPrefabOverrides());

		if (p_parent)
		{
			copy.SetParent(*p_parent);
		}

		for (auto* child : p_actor.GetChildren())
		{
			duplicate(*child, &copy);
		}

		return &copy;
	};

	return duplicate(p_source, p_source.GetParent());
}

bool WpCore::SceneSystem::Scene::DestroyActor(ECS::Actor& p_target)
{
	if (std::find(m_actors.begin(), m_actors.end(), &p_target) == m_actors.end())
	{
		return false;
	}

	/* Deferred: the actor (and its subtree) is deleted by CollectGarbages, at the end of
	 * the frame. Doing it here would invalidate any loop over the actors of the scene and
	 * would delete the object whose callback asked for the destruction */
	p_target.MarkAsDestroy();

	return true;
}

bool WpCore::SceneSystem::Scene::DestroyActorImmediate(ECS::Actor& p_target)
{
	auto found = std::find(m_actors.begin(), m_actors.end(), &p_target);

	if (found == m_actors.end())
	{
		return false;
	}

	/* Unlink first: the destructor fires the destruction events, and a listener that looks
	 * for an actor by name/tag/ID/GUID must not find this one half destroyed */
	m_actors.erase(found);
	InvalidateGUIDIndex();

	delete &p_target;

	return true;
}

void WpCore::SceneSystem::Scene::MoveActorToBack(ECS::Actor& p_actor)
{
	auto found = std::find(m_actors.begin(), m_actors.end(), &p_actor);

	if (found != m_actors.end())
	{
		std::rotate(found, found + 1, m_actors.end());
	}
}

void WpCore::SceneSystem::Scene::CollectGarbages()
{
	ZoneScoped;

	/* Two passes on purpose. Deleting inside remove_if would leave the doomed actor in
	 * m_actors while its destructor runs: a listener of DestroyedEvent doing a lookup would
	 * find an actor that is already being released. Unlinking the whole batch first also
	 * makes the destructors free to create actors (a respawn) without touching the vector
	 * this pass iterates over. */
	std::vector<ECS::Actor*> garbages;

	for (auto it = m_actors.begin(); it != m_actors.end();)
	{
		auto* actor = *it;

		if (!actor || !actor->IsAlive())
		{
			if (actor)
			{
				garbages.push_back(actor);
			}

			it = m_actors.erase(it);
		}
		else
		{
			++it;
		}
	}

	if (garbages.empty())
	{
		return;
	}

	InvalidateGUIDIndex();

	for (auto* actor : garbages)
	{
		delete actor;
	}
}

WpCore::ECS::Actor* WpCore::SceneSystem::Scene::FindActorByName(const std::string& p_name) const
{
	auto result = std::find_if(m_actors.begin(), m_actors.end(), [p_name](WpCore::ECS::Actor* element)
	{ 
		return element->GetName() == p_name;
	});

	if (result != m_actors.end())
		return *result;
	else
		return nullptr;
}

WpCore::ECS::Actor* WpCore::SceneSystem::Scene::FindActorByTag(const std::string & p_tag) const
{
	auto result = std::find_if(m_actors.begin(), m_actors.end(), [p_tag](WpCore::ECS::Actor* element)
	{
		return element->GetTag() == p_tag;
	});

	if (result != m_actors.end())
		return *result;
	else
		return nullptr;
}

WpCore::ECS::Actor* WpCore::SceneSystem::Scene::FindActorByID(int64_t p_id) const
{
	auto result = std::find_if(m_actors.begin(), m_actors.end(), [p_id](WpCore::ECS::Actor* element)
	{
		return element->GetID() == p_id;
	});

	if (result != m_actors.end())
		return *result;
	else
		return nullptr;
}

void WpCore::SceneSystem::Scene::InvalidateGUIDIndex() const
{
	m_guidIndexDirty = true;
}

void WpCore::SceneSystem::Scene::RebuildGUIDIndex() const
{
	m_actorsByGUID.clear();
	m_actorsByGUID.reserve(m_actors.size());

	for (auto* actor : m_actors)
	{
		if (!actor)
		{
			continue;
		}

		const uint64_t guid = actor->GetGUID();

		/* 0 is not an identity: an actor without a GUID is simply not resolvable */
		if (guid == 0)
		{
			continue;
		}

		if (!m_actorsByGUID.try_emplace(guid, actor).second && !m_warnedAboutDuplicateGUIDs)
		{
			/* Duplicated GUIDs (a hand edited scene, a copy pasted file) used to be resolved
			 * silently by the first actor in the list; the index does the same, but it is
			 * worth one warning because the rest of the engine assumes GUIDs are unique */
			WPLOG_WARNING(std::format(
				"Scene contains more than one actor with the GUID {}: references to it resolve to the first one",
				guid
			));

			m_warnedAboutDuplicateGUIDs = true;
		}
	}

	m_guidIndexDirty = false;
	m_guidIndexGeneration = WpCore::ECS::Actor::GetGUIDGeneration();
}

WpCore::ECS::Actor* WpCore::SceneSystem::Scene::FindActorByGUID(uint64_t p_guid) const
{
	if (p_guid == 0)
	{
		return nullptr;
	}

	/* The index is rebuilt when the scene changed (an actor was added or removed) or when
	 * any GUID was reassigned anywhere (deserialization, duplication) */
	if (m_guidIndexDirty || m_guidIndexGeneration != WpCore::ECS::Actor::GetGUIDGeneration())
	{
		RebuildGUIDIndex();
	}

	if (auto it = m_actorsByGUID.find(p_guid); it != m_actorsByGUID.end())
	{
		return it->second;
	}

	return nullptr;
}

std::vector<std::reference_wrapper<WpCore::ECS::Actor>> WpCore::SceneSystem::Scene::FindActorsByName(const std::string & p_name) const
{
	std::vector<std::reference_wrapper<WpCore::ECS::Actor>> actors;

	for (auto actor : m_actors)
	{
		if (actor->GetName() == p_name)
			actors.push_back(std::ref(*actor));
	}

	return actors;
}

std::vector<std::reference_wrapper<WpCore::ECS::Actor>> WpCore::SceneSystem::Scene::FindActorsByTag(const std::string & p_tag) const
{
	std::vector<std::reference_wrapper<WpCore::ECS::Actor>> actors;

	for (auto actor : m_actors)
	{
		if (actor->GetTag() == p_tag)
			actors.push_back(std::ref(*actor));
	}

	return actors;
}

WpCore::ECS::Components::CCamera* WpCore::SceneSystem::Scene::FindMainCamera() const
{
	for (WpCore::ECS::Components::CCamera* camera : m_fastAccessComponents.cameras)
	{
		if (camera->owner.IsActive())
		{
			return camera;
		}
	}

	return nullptr;
}

void WpCore::SceneSystem::Scene::OnComponentAdded(ECS::Components::AComponent& p_compononent)
{
	if (auto result = dynamic_cast<ECS::Components::CModelRenderer*>(&p_compononent))
		m_fastAccessComponents.modelRenderers.push_back(result);

	if (auto result = dynamic_cast<ECS::Components::CCamera*>(&p_compononent))
		m_fastAccessComponents.cameras.push_back(result);

	if (auto result = dynamic_cast<ECS::Components::CLight*>(&p_compononent))
		m_fastAccessComponents.lights.push_back(result);

	if (auto result = dynamic_cast<ECS::Components::CPostProcessStack*>(&p_compononent))
		m_fastAccessComponents.postProcessStacks.push_back(result);

	if (auto result = dynamic_cast<ECS::Components::CReflectionProbe*>(&p_compononent))
		m_fastAccessComponents.reflectionProbes.push_back(result);
}

void WpCore::SceneSystem::Scene::OnComponentRemoved(ECS::Components::AComponent& p_compononent)
{
	if (auto result = dynamic_cast<ECS::Components::CModelRenderer*>(&p_compononent))
		m_fastAccessComponents.modelRenderers.erase(std::remove(m_fastAccessComponents.modelRenderers.begin(), m_fastAccessComponents.modelRenderers.end(), result), m_fastAccessComponents.modelRenderers.end());

	if (auto result = dynamic_cast<ECS::Components::CCamera*>(&p_compononent))
		m_fastAccessComponents.cameras.erase(std::remove(m_fastAccessComponents.cameras.begin(), m_fastAccessComponents.cameras.end(), result), m_fastAccessComponents.cameras.end());

	if (auto result = dynamic_cast<ECS::Components::CLight*>(&p_compononent))
		m_fastAccessComponents.lights.erase(std::remove(m_fastAccessComponents.lights.begin(), m_fastAccessComponents.lights.end(), result), m_fastAccessComponents.lights.end());

	if (auto result = dynamic_cast<ECS::Components::CPostProcessStack*>(&p_compononent))
		m_fastAccessComponents.postProcessStacks.erase(std::remove(m_fastAccessComponents.postProcessStacks.begin(), m_fastAccessComponents.postProcessStacks.end(), result), m_fastAccessComponents.postProcessStacks.end());

	if (auto result = dynamic_cast<ECS::Components::CReflectionProbe*>(&p_compononent))
		m_fastAccessComponents.reflectionProbes.erase(std::remove(m_fastAccessComponents.reflectionProbes.begin(), m_fastAccessComponents.reflectionProbes.end(), result), m_fastAccessComponents.reflectionProbes.end());
}

std::vector<WpCore::ECS::Actor*>& WpCore::SceneSystem::Scene::GetActors()
{
	return m_actors;
}

const WpCore::SceneSystem::Scene::FastAccessComponents& WpCore::SceneSystem::Scene::GetFastAccessComponents() const
{
	return m_fastAccessComponents;
}

void WpCore::SceneSystem::Scene::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_root)
{
	tinyxml2::XMLNode* sceneNode = p_doc.NewElement("scene");
	p_root->InsertEndChild(sceneNode);

	tinyxml2::XMLNode* actorsNode = p_doc.NewElement("actors");
	sceneNode->InsertEndChild(actorsNode);

	for (auto& actor : m_actors)
	{
		if (actor->IsPrefabInstance() && actor->ArePrefabOverridesTracked())
		{
			/* Refresh the override set so the scene always describes the current instance tweaks */
			PrefabOperations::UpdateOverrides(*actor);
		}

		actor->OnSerialize(p_doc, actorsNode);
	}
}

void WpCore::SceneSystem::Scene::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_root)
{
	tinyxml2::XMLNode* actorsRoot = p_root->FirstChildElement("actors");

	if (actorsRoot)
	{
		tinyxml2::XMLElement* currentActor = actorsRoot->FirstChildElement("actor");

		int64_t maxID = 1;

		while (currentActor)
		{
			auto& actor = CreateActor();
			actor.OnDeserialize(p_doc, currentActor);
			maxID = std::max(actor.GetID() + 1, maxID);
			currentActor = currentActor->NextSiblingElement("actor");
		}

		m_availableID = maxID;

		/* We recreate the hierarchy of the scene by attaching children to their parents */
		for (auto actor : m_actors)
		{
			if (actor->GetParentID() > 0)
			{
				if (auto found = FindActorByID(actor->GetParentID()); found)
					actor->SetParent(*found);
			}
		}

		/* Prefab instances that track their overrides are synchronized with their prefab asset:
		   changes made to the prefab are applied, while instance tweaks are preserved. */
		const auto loadedActors = m_actors;

		PrefabOperations::PrefabSyncOptions syncOptions;
		syncOptions.createActor = [this]() -> ECS::Actor& { return CreateActor(); };
		syncOptions.destroyActor = [](ECS::Actor& p_actor) { p_actor.MarkAsDestroy(); };

		for (auto actor : loadedActors)
		{
			if (actor->HasPrefabSource() && actor->ArePrefabOverridesTracked())
			{
				PrefabOperations::SynchronizeInstance(*actor, syncOptions);
			}
		}
	}
}