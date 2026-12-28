/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include <WpTools/Eventing/Event.h>

#include <WpWindowing/Inputs/InputBinding.h>
#include <WpWindowing/Inputs/InputMapFormat.h>
#include <WpWindowing/Inputs/InputManager.h>

namespace WpWindowing::Inputs
{
	/**
	* Maps named actions ("Jump", "MoveForward") to one or more physical inputs,
	* so game code and scripts never ask for a key or a gamepad button directly.
	*
	* An action is active while any of its bindings is active. Buttons and keys
	* report 0 or 1; axis bindings report 0..1, with the dead zone removed and
	* the remaining range rescaled (a fully tilted stick or trigger returns 1).
	*
	* Availability follows the input frame: IsActionPressed/Released compare the
	* current state with the state captured when the InputManager cleared the
	* previous frame (InputManager::FrameClearedEvent), which is the same hook
	* that resets the keyboard and gamepad transitions.
	*/
	class InputActionMap
	{
	public:
		/**
		* Creates an action map reading from the given input manager
		* @param p_inputManager (Must outlive this instance)
		*/
		explicit InputActionMap(InputManager& p_inputManager);

		/**
		* Stops listening to the input manager
		*/
		~InputActionMap();

		InputActionMap(const InputActionMap&) = delete;
		InputActionMap& operator=(const InputActionMap&) = delete;
		InputActionMap(InputActionMap&&) = delete;
		InputActionMap& operator=(InputActionMap&&) = delete;

		/**
		* Binds an input to an action (Binding the same input twice is ignored)
		* @param p_action
		* @param p_binding
		*/
		void Bind(const std::string& p_action, const InputBinding& p_binding);

		/**
		* Removes one binding from an action
		* @param p_action
		* @param p_binding (Must be identical to the bound one)
		* @return true if the binding was found and removed
		*/
		bool Unbind(const std::string& p_action, const InputBinding& p_binding);

		/**
		* Removes every binding of an action (The action stops existing)
		* @param p_action
		* @return true if the action existed
		*/
		bool UnbindAll(const std::string& p_action);

		/**
		* Removes every action
		*/
		void Clear();

		/**
		* Returns true if the action has at least one binding
		* @param p_action
		*/
		bool IsBound(const std::string& p_action) const;

		/**
		* Returns the bindings of an action (Empty when the action is unknown)
		* @param p_action
		*/
		std::vector<InputBinding> GetBindings(const std::string& p_action) const;

		/**
		* Returns the name of every action that has at least one binding
		* @note Sorted, so the same set of actions always comes out in the same order
		* (the map is unordered; the file format depends on this)
		*/
		std::vector<std::string> GetActions() const;

		/**
		* Loads the actions and bindings of an input map file (see InputMapFormat)
		* @param p_path
		* @param p_clearExisting (true replaces the current map with the file)
		* @note A bad line is reported in the report and skipped, so one typo does
		* not leave the game without controls; the map is only cleared once the file
		* was read successfully
		*/
		InputMapReport LoadFromFile(const std::string& p_path, bool p_clearExisting = true);

		/**
		* Writes every action and binding to a file (see InputMapFormat)
		* @param p_path (Missing directories are created)
		* @return false when the file could not be written
		*/
		bool SaveToFile(const std::string& p_path) const;

		/**
		* Returns true while any binding of the action is active
		* @param p_action
		*/
		bool IsActionDown(const std::string& p_action) const;

		/**
		* Returns true if the action became active during the current frame
		* @param p_action
		*/
		bool IsActionPressed(const std::string& p_action) const;

		/**
		* Returns true if the action stopped being active during the current frame
		* @param p_action
		*/
		bool IsActionReleased(const std::string& p_action) const;

		/**
		* Returns how strongly the action is active: 0 when inactive, 1 when a
		* key/button binding is held or an axis is at its limit
		* @param p_action
		*/
		float GetActionValue(const std::string& p_action) const;

	private:
		/**
		* Returns the activation amount of a single binding (0..1)
		* @param p_binding
		*/
		float GetBindingValue(const InputBinding& p_binding) const;

		/**
		* Captures the current activation state, once the input frame is cleared
		*/
		void OnFrameCleared();

	private:
		InputManager& m_inputManager;
		WpTools::Eventing::ListenerID m_frameClearedListener;
		std::unordered_map<std::string, std::vector<InputBinding>> m_bindings;

		/* Activation state at the end of the previous frame, used for the
		 * pressed/released transitions */
		std::unordered_map<std::string, bool> m_wasActive;
	};
}
