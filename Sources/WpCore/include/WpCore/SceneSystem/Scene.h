/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include <WpCore/API/ISerializable.h>
#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CCamera.h>
#include <WpCore/ECS/Components/CLight.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/ECS/Components/CPostProcessStack.h>
#include <WpCore/ECS/Components/CReflectionProbe.h>
#include <WpTools/Utils/OptRef.h>

namespace WpCore::SceneSystem
{
	/**
	* The scene is a set of actors
	*/
	class Scene : public API::ISerializable
	{
	public:
		/**
		* Contains a set of vectors of components that are sorted. It allows fast
		* manipulation of components without parsing the whole scene
		*/
		struct FastAccessComponents
		{
			std::vector<ECS::Components::CModelRenderer*> modelRenderers;
			std::vector<ECS::Components::CCamera*> cameras;
			std::vector<ECS::Components::CLight*> lights;
			std::vector<ECS::Components::CPostProcessStack*> postProcessStacks;
			std::vector<ECS::Components::CReflectionProbe*> reflectionProbes;
		};

		/**
		* Constructor of the scene
		*/
		Scene(
			const std::filesystem::path& p_projectAssetsPath = "",
			const std::filesystem::path& p_engineAssetsPath = ""
		);

		/**
		* Handle the memory de-allocation of every actors
		*/
		~Scene();

		/**
		* Add a default camera to the scene
		*/
		void AddDefaultCamera();

		/**
		* Add default lights to the scene
		*/
		void AddDefaultLights();

		/**
		* Add default lights to the scene
		*/
		void AddDefaultReflections();

		/**
		* Add default post-process stack to the scene
		*/
		void AddDefaultPostProcessStack();

		/**
		* Add default skysphere to the scene
		*/
		void AddDefaultSkysphere();

		/**
		* Add default atmosphere to the scene
		*/
		void AddDefaultAtmosphere();

		/**
		* Enters play mode: wakes every actor and runs OnAwake, OnEnable and OnStart on the
		* active ones. Calling it on a scene that is already playing does nothing.
		*/
		void Play();

		/**
		* Leaves play mode without deleting anything: every live actor is disabled (OnDisable)
		* and put back to sleep, so its content is exactly what the scene had before Play().
		*
		* Awake and Start are once per component, per instance: playing the scene again runs
		* OnEnable again (paired with the OnDisable that Stop() produced) but not OnAwake and
		* OnStart. A host that wants the authored state back, components included, has to
		* reload the scene (what the editor does on Stop, from its own snapshot).
		*/
		void Stop();

		/**
		* Freezes the per frame dispatches (Update, FixedUpdate, LateUpdate) without leaving
		* play mode. Doing it at scene level keeps physics, audio and the callbacks in the same
		* state, no matter which host drives the frame.
		*/
		void Pause();

		/**
		* Resumes the per frame dispatches after Pause()
		*/
		void Resume();

		/**
		* Returns true if the scene is playing
		*/
		bool IsPlaying() const;

		/**
		* Returns true if the scene is playing but paused
		*/
		bool IsPaused() const;

		/**
		* Update every actors
		* @param p_deltaTime
		*/
		void Update(float p_deltaTime);

		/**
		* Update every actors 60 frames per seconds
		* @param p_deltaTime
		*/
		void FixedUpdate(float p_deltaTime);

		/**
		* Update every actors lately
		* @param p_deltaTime
		*/
		void LateUpdate(float p_deltaTime);

		/**
		* Create an actor with a default name and return a reference to it.
		*/
		ECS::Actor& CreateActor();

		/**
		* Create an actor with the given name and return a reference to it.
		* @param p_name
		* @param p_tag
		*/
		ECS::Actor& CreateActor(const std::string& p_name, const std::string& p_tag = "");

		/**
		* Instantiate a prefab and return its root actor.
		* @param p_prefabPath
		*/
		ECS::Actor* InstantiatePrefab(const std::string& p_prefabPath);

		/**
		* Instantiate a prefab under the given parent and return its root actor.
		* @param p_prefabPath
		* @param p_parent
		*/
		ECS::Actor* InstantiatePrefab(const std::string& p_prefabPath, ECS::Actor& p_parent);

		/**
		* Creates a deep copy of the given actor and of its children, and inserts it
		* in the scene under the same parent. The copies receive brand new IDs and GUIDs.
		* @param p_source
		*/
		ECS::Actor* DuplicateActor(ECS::Actor& p_source);

		/**
		* Marks the actor (and its subtree) for destruction and returns true if it belongs to
		* this scene.
		*
		* This is the route scripts, editor actions and gameplay code are expected to use: it
		* does not deallocate anything, so it is safe from inside a callback or from inside a
		* loop over the actors of the scene. The actor stops receiving per frame callbacks
		* right away and is deleted by CollectGarbages at the end of the frame, where its
		* destruction callbacks run.
		* @param p_target (The actor to remove from the scene)
		*/
		bool DestroyActor(ECS::Actor& p_target);

		/**
		* Destroys the actor right now: unlinks it from the scene and deletes it, running its
		* destruction callbacks on the spot.
		*
		* Only for teardown paths that cannot wait for the end of the frame (and that are not
		* iterating over the scene). Everything else should go through DestroyActor, which is
		* the same operation deferred: deleting an actor in the middle of a loop over
		* GetActors() invalidates the loop, and deleting it from inside one of its own
		* callbacks deletes the object whose method is running.
		* @param p_target (The actor to remove from the scene)
		*/
		bool DestroyActorImmediate(ECS::Actor& p_target);

		/**
		* Move the given actor at the end of the actor list, which defines the order in which
		* actors are stored, updated and serialized
		* @param p_actor
		*/
		void MoveActorToBack(ECS::Actor& p_actor);

		/**
		* Deletes the actors marked for destruction.
		*
		* The doomed actors are first unlinked from the scene and only then deleted, so a
		* listener of the destruction events cannot find a half destroyed actor by name, tag,
		* ID or GUID while the actor is being released. Called once per frame by
		* SceneManager::Update, which is the point of the frame where destruction really
		* happens.
		*/
		void CollectGarbages();

		/**
		* Return the first actor identified by the given name, or nullptr on fail
		* @param p_name
		*/
		ECS::Actor* FindActorByName(const std::string& p_name) const;

		/**
		* Return the first actor identified by the given tag, or nullptr on fail
		* @param p_tag
		*/
		ECS::Actor* FindActorByTag(const std::string& p_tag) const;

		/**
		* Return the actor identified by the given ID (Returns nullptr on fail)
		* @param p_id
		*/
		ECS::Actor* FindActorByID(int64_t p_id) const;

		/**
		* Return the actor identified by the given GUID (Returns nullptr on fail)
		* @note O(1): the scene keeps a GUID -> actor index, rebuilt only when actors are
		* added/removed or when any GUID was reassigned (Actor::GetGUIDGeneration)
		* @param p_guid
		*/
		ECS::Actor* FindActorByGUID(uint64_t p_guid) const;

		/**
		* Return every actors identified by the given name
		* @param p_name
		*/
		std::vector<std::reference_wrapper<ECS::Actor>> FindActorsByName(const std::string& p_name) const;

		/**
		* Return every actors identified by the given tag
		* @param p_tag
		*/
		std::vector<std::reference_wrapper<ECS::Actor>> FindActorsByTag(const std::string& p_tag) const;

		/**
		* Parse the scene to find the main camera
		*/
		WpCore::ECS::Components::CCamera* FindMainCamera() const;

		/**
		* Callback method called everytime a component is added on an actor of the scene
		* @param p_component
		*/
		void OnComponentAdded(ECS::Components::AComponent& p_compononent);

		/**
		* Callback method called everytime a component is removed on an actor of the scene
		* @param p_component
		*/
		void OnComponentRemoved(ECS::Components::AComponent& p_compononent);

		/**
		* Return a reference on the actor map
		*/
		std::vector<WpCore::ECS::Actor*>& GetActors();

		/**
		* Return the fast access components data structure
		*/
		const FastAccessComponents& GetFastAccessComponents() const;

		/**
		* Serialize the scene
		* @param p_doc
		* @param p_root
		*/
		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_root) override;

		/**
		* Deserialize the scene
		* @param p_doc
		* @param p_root
		*/
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_root) override;

	private:
		std::filesystem::path GetRealAssetPath(const std::string& p_path) const;
		void BeginBatchActorCreation();
		void EndBatchActorCreation(bool p_startCreatedActors);
		ECS::Actor* InstantiatePrefabInternal(const std::string& p_prefabPath, WpTools::Utils::OptRef<ECS::Actor> p_parent);

		/**
		* Rebuilds m_actorsByGUID from m_actors. Mutable members: the index is a cache, and
		* building it from a const lookup is an implementation detail
		*/
		void RebuildGUIDIndex() const;

		/**
		* Marks the GUID index as stale (an actor was added or removed)
		*/
		void InvalidateGUIDIndex() const;

		int64_t m_availableID = 1;
		bool m_isPlaying = false;
		bool m_paused = false;
		bool m_batchActorCreation = false;
		std::vector<ECS::Actor*> m_actors;

		/* GUID -> actor cache (see FindActorByGUID) */
		mutable std::unordered_map<uint64_t, ECS::Actor*> m_actorsByGUID;
		mutable bool m_guidIndexDirty = true;
		mutable uint64_t m_guidIndexGeneration = 0;
		mutable bool m_warnedAboutDuplicateGUIDs = false;
		/* GUIDs, not references: an actor created inside a batch can be destroyed before the
		 * batch ends (a component that destroys its own actor, a prefab that spawns and kills
		 * something), and a stored reference would dangle at EndBatchActorCreation */
		std::vector<uint64_t> m_batchCreatedActors;

		FastAccessComponents m_fastAccessComponents;
		std::filesystem::path m_projectAssetsPath;
		std::filesystem::path m_engineAssetsPath;
	};
}
