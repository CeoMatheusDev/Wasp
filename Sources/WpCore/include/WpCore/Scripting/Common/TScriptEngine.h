/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <filesystem>
#include <string>
#include <unordered_set>

#include <WpCore/Scripting/Common/EScriptingLanguage.h>

namespace WpPhysics::Entities
{
	struct ContactInfo;
}

namespace WpCore::ECS::Components
{
	class Behaviour;
	class CPhysicalObject;
}

namespace WpCore::Scripting
{
	/**
	* Interface for any scripting backend to implement.
	* This class defines the necessary methods that a scripting engine should provide
	* to interact with the engine's components and handle various lifecycle events.
	*/
	template<EScriptingLanguage Language, class Context>
	class TScriptEngine
	{
	public:
		/**
		* Constructor of the generic script engine
		* @param p_projectAssetsPath
		* @param p_engineAssetsPath
		*/
		TScriptEngine(
			const std::filesystem::path& p_projectAssetsPath,
			const std::filesystem::path& p_engineAssetsPath
		);

		/**
		* Destructor of the generic script engine (virtual to allow polymorphism)
		*/
		virtual ~TScriptEngine();

		/**
		* Create necessary project files.
		* @param p_projectFolder Root folder of the user's project
		* @param p_force
		*/
		bool CreateProjectFiles(const std::filesystem::path& p_projectFolder, bool p_force = false);

		/**
		* Returns a list of valid extensions for scripts.
		*/
		std::unordered_set<std::string> GetValidExtensions();

		/**
		* Returns the content for a default script
		* @param p_name Name of the class or object represented by this script
		*/
		std::string GetDefaultScriptContent(const std::string& p_name);

		/**
		* Returns the extension for a default script
		*/
		std::string GetDefaultExtension();

		/**
		* Adds a behaviour to the scripting engine.
		* @param p_toAdd The behaviour to add.
		*/
		void AddBehaviour(WpCore::ECS::Components::Behaviour& p_toAdd);

		/**
		* Removes a behaviour from the scripting engine.
		* @param p_toRemove The behaviour to remove.
		*/
		void RemoveBehaviour(WpCore::ECS::Components::Behaviour& p_toRemove);

		/**
		* Reloads the scripting engine.
		*/
		void Reload();

		/**
		* Checks if the scripting engine is in a good state.
		* @return True if the engine is okay, false otherwise.
		*/
		bool IsOk() const;

		/**
		* Called when a behaviour is awakened.
		* @param p_target The target behaviour.
		*/
		void OnAwake(WpCore::ECS::Components::Behaviour& p_target);

		/**
		* Called when a behaviour starts.
		* @param p_target The target behaviour.
		*/
		void OnStart(WpCore::ECS::Components::Behaviour& p_target);

		/**
		* Called when a behaviour is enabled.
		* @param p_target The target behaviour.
		*/
		void OnEnable(WpCore::ECS::Components::Behaviour& p_target);

		/**
		* Called when a behaviour is disabled.
		* @param p_target The target behaviour.
		*/
		void OnDisable(WpCore::ECS::Components::Behaviour& p_target);

		/**
		* Called when a behaviour is destroyed.
		* @param p_target The target behaviour.
		*/
		void OnDestroy(WpCore::ECS::Components::Behaviour& p_target);

		/**
		* Called every frame to update a behaviour.
		* @param p_target The target behaviour.
		* @param p_deltaTime The time elapsed since the last frame.
		*/
		void OnUpdate(WpCore::ECS::Components::Behaviour& p_target, float p_deltaTime);

		/**
		* Called every physics frame to update a behaviour.
		* @param p_target The target behaviour.
		* @param p_deltaTime The time elapsed since the last physics frame.
		*/
		void OnFixedUpdate(WpCore::ECS::Components::Behaviour& p_target, float p_deltaTime);

		/**
		* Called every frame after OnUpdate to perform late updates on a behaviour.
		* @param p_target The target behaviour.
		* @param p_deltaTime The time elapsed since the last frame.
		*/
		void OnLateUpdate(WpCore::ECS::Components::Behaviour& p_target, float p_deltaTime);

		/**
		* Called when a behaviour's owner enters a collision with another physical object.
		* @param p_target The target behaviour.
		* @param p_otherObject The other physical object involved in the collision.
		*/
		void OnCollisionEnter(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject);

		/**
		* Called when a behaviour's owner stays in collision with another physical object.
		* @param p_target The target behaviour.
		* @param p_otherObject The other physical object involved in the collision.
		*/
		void OnCollisionStay(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject);

		/**
		* Called when a behaviour's owner exits a collision with another physical object.
		* @param p_target The target behaviour.
		* @param p_otherObject The other physical object involved in the collision.
		*/
		void OnCollisionExit(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject);

		/**
		* Called when a behaviour's owner enters a collision with another physical object.
		* Contrary to OnCollisionEnter, the contact details are given to the script.
		* @param p_target The target behaviour.
		* @param p_otherObject The other physical object involved in the collision.
		* @param p_contact The contact point, normal and impulse.
		*/
		void OnContactEnter(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact);

		/**
		* Called when a behaviour's owner stays in collision with another physical object.
		* @param p_target The target behaviour.
		* @param p_otherObject The other physical object involved in the collision.
		* @param p_contact The contact point, normal and impulse.
		*/
		void OnContactStay(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact);

		/**
		* Called when a behaviour's owner exits a collision with another physical object.
		* @param p_target The target behaviour.
		* @param p_otherObject The other physical object involved in the collision.
		* @param p_contact The last known contact point, normal and impulse.
		*/
		void OnContactExit(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact);

		/**
		* Called when a behaviour's owner enters a trigger with another physical object.
		* @param p_target The target behaviour.
		* @param p_otherObject The other physical object involved in the trigger.
		*/
		void OnTriggerEnter(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject);

		/**
		* Called when a behaviour's owner stays in a trigger with another physical object.
		* @param p_target The target behaviour.
		* @param p_otherObject The other physical object involved in the trigger.
		*/
		void OnTriggerStay(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject);

		/**
		* Called when a behaviour's owner exits a trigger with another physical object.
		* @param p_target The target behaviour.
		* @param p_otherObject The other physical object involved in the trigger.
		*/
		void OnTriggerExit(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject);

	protected:
		Context m_context;
	};
}
