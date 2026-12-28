/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <WpWindowing/Inputs/InputBinding.h>

namespace WpWindowing::Inputs
{
	/**
	* One line of an input map file: an action name and one of its bindings
	*/
	struct InputMapEntry
	{
		std::string action;
		InputBinding binding;
	};

	/**
	* Outcome of reading an input map
	* @note A bad line is an issue, not a failure: it is skipped and the rest of
	* the file is still loaded, so one typo does not leave the game without
	* controls. success is false only when the whole file is unusable (unknown
	* version).
	*/
	struct InputMapReport
	{
		/** False when the file must be ignored as a whole */
		bool success = false;
		/** Distinct actions found */
		uint32_t actions = 0;
		/** Bindings found */
		uint32_t bindings = 0;
		/** Per-line problems, in file order ("line 7: unknown key 'SPACEBAR'") */
		std::vector<std::string> issues;
	};

	/**
	* The on-disk format of an InputActionMap.
	*
	* A text file, one binding per line, so an action can appear as many times
	* as it has bindings (the format has no sections, which keeps it readable
	* and diff-friendly):
	*
	* ; WaspEngine input map - version 1
	* Jump = Key:SPACE
	* Jump = GamepadButton:SOUTH
	* MoveRight = GamepadAxis:LEFT_X:1:0.2
	* MoveLeft = GamepadAxis:LEFT_X:-1:0.2
	* Fire = MouseButton:LEFT
	*
	* The right side is <Type>:<Name>[:<direction>:<threshold>]; direction and
	* threshold only apply to GamepadAxis (defaults 1 and 0.25). Names come from
	* InputNames (EKey without the KEY_ prefix, EGamepadButton as in the enum).
	* Blank lines, ';' and '#' comments are ignored.
	*
	* Nothing here touches SDL or the filesystem: the format is pure text, so it
	* can be read/written by tools and tested without a window
	* (InputActionMap::LoadFromFile/SaveToFile do the I/O).
	*/
	class InputMapFormat
	{
	public:
		/** Version written by Write; Read rejects versions above it */
		static constexpr uint32_t kVersion = 1;

		/**
		* Serializes entries into the text format (one line per entry, in order)
		* @param p_entries
		*/
		static std::string Write(const std::vector<InputMapEntry>& p_entries);

		/**
		* Parses the text format
		* @param p_text
		* @param p_report (Filled with the counts and the issues)
		*/
		static std::vector<InputMapEntry> Read(std::string_view p_text, InputMapReport& p_report);

		/**
		* Returns the binding spec written/read for one binding
		* (Exposed for tools and for the editor UI)
		* @param p_binding
		*/
		static std::string ToString(const InputBinding& p_binding);

		/**
		* Parses one binding spec ("GamepadAxis:LEFT_X:1:0.2")
		* @param p_spec
		* @param p_outBinding
		* @param p_issue (Filled when the spec is invalid)
		*/
		static bool ParseBinding(std::string_view p_spec, InputBinding& p_outBinding, std::string& p_issue);
	};
}
