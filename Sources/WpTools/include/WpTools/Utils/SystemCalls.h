/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>


namespace WpTools::Utils
{
	class SystemCalls
	{
	public:
		/**
		* Disabled constructor
		*/
		SystemCalls() = delete;

		/**
		* Open the windows explorer at the given path
		* @param p_path
		*/
		static void ShowInExplorer(const std::string& p_path);

		/**
		* Open the given file with the default application
		* @param p_file
		* @param p_workingDir
		*/
		static void OpenFile(const std::string& p_file, const std::string & p_workingDir = "");

		/**
		* Run a program
		* @param p_file
		* @param p_workingDir
		*/
		static void RunProgram(const std::string& p_file, const std::string& p_workingDir = "");

		/**
		* Apply the given icon image to an executable icon resource.
		* @note No-op on Linux, as executable files don't embed icons.
		* @param p_executablePath
		* @param p_iconData
		* @param p_iconWidth
		* @param p_iconHeight
		*/
		static bool SetExecutableIcon(
			const std::filesystem::path& p_executablePath,
			std::span<const uint8_t> p_iconData,
			uint32_t p_iconWidth,
			uint32_t p_iconHeight
		);

		/**
		* Open the given file for edition with the default application
		* @param p_file
		*/
		static void EditFile(const std::string& p_file);

		/**
		* Open the given url with the default browser
		* @param p_url
		*/
		static void OpenURL(const std::string& p_url);

		/**
		* Return the path to APPDATA
 		*/
		static std::string GetPathToAppdata();

		/**
		* Return the full path of the running executable, so relative
		* resources can be located without relying on the value of argv[0] or
		* on the current working directory.
		* @return Empty path when the executable path cannot be determined
		*/
		static std::filesystem::path GetExecutablePath();

		/**
		* Returns true if the given program can be found in PATH (or exists as
		* given, when it contains a path separator). Never invokes a shell.
		* @param p_program Program name or path to look up
		*/
		static bool CommandExists(const std::string& p_program);

		/**
		* Executes a program synchronously, without a shell: every argument is
		* passed to the program verbatim, so paths and user text cannot be
		* interpreted as shell syntax. Returns the process exit code, or -1
		* when the program could not be started.
		* @param p_program Program name (PATH lookup) or path
		* @param p_args Arguments (excluding the program name)
		*/
		static int RunAndWait(const std::string& p_program, const std::vector<std::string>& p_args);

		/**
		* Executes a program synchronously without a shell and captures its
		* standard output. Standard error is discarded.
		* @return The process exit code, or -1 when the program could not be started
		* @param p_program Program name (PATH lookup) or path
		* @param p_args Arguments (excluding the program name)
		* @param p_stdout Receives everything the program wrote to stdout
		*/
		static int RunAndCapture(const std::string& p_program, const std::vector<std::string>& p_args, std::string& p_stdout);

		/**
		* Executes a program synchronously without a shell and returns true when
		* it exited with code 0. Prefer this over ExecuteCommand() whenever the
		* command is built from known parts instead of a single trusted string.
		* @param p_program Program name (PATH lookup) or path
		* @param p_args Arguments (excluding the program name)
		* @param p_workingDir Optional working directory for the child process
		*/
		static bool ExecuteProgram(const std::string& p_program, const std::vector<std::string>& p_args, const std::string& p_workingDir = "");

		/**
		* Starts a program detached (the caller does not wait for it), without
		* a shell. Used to open files/URLs with the desktop's default handler.
		* @param p_program Program name (PATH lookup) or path
		* @param p_args Arguments (excluding the program name)
		* @param p_workingDir Optional working directory for the child process
		*/
		static void SpawnDetached(const std::string& p_program, const std::vector<std::string>& p_args, const std::string& p_workingDir = "");

		/**
		* Execute a custom command. Returns true if the command invocation succeeded
		* @note Legacy API: the string is interpreted by a shell (cmd.exe on
		* Windows, /bin/sh on Linux), so it must only ever receive trusted,
		* user-configured commands - never file paths or user text. Prefer
		* ExecuteProgram()/RunAndWait() with an argument vector.
		* @param p_command
		*/
		static bool ExecuteCommand(const std::string_view p_command);
	};
}
