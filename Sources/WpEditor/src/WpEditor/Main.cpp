/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#include <WpEditor/Core/Application.h>
#include <WpEditor/Core/ProjectHub.h>
#include <WpEditor/Settings/EditorSettings.h>
#include <WpEditor/Utils/FileSystem.h>
#include <WpEditor/Utils/ProjectManagement.h>

#include <WpRendering/Utils/Defines.h>
#include <WpRendering/Utils/ResourceTracking.h>

#include <WpTools/Profiling/TracyAllocators.h>
#include <WpTools/Utils/String.h>
#include <WpTools/Utils/SystemCalls.h>

#include <WpWindowing/Context/Device.h>

#include <WpDebug/Logger.h>

#ifdef _WIN32
#undef APIENTRY
#include "Windows.h"
#endif

FORCE_DEDICATED_GPU

namespace
{
	/**
	* Shows a blocking error dialog (MessageBox on Windows, Zenity on Linux)
	* @param p_errorMessage
	*/
	void ShowErrorDialog(const std::string& p_errorMessage)
	{
		const std::string message = "Wasp requires a Vulkan 1.2-capable GPU and driver.\r\n" + p_errorMessage;

#ifdef _WIN32
		MessageBox(0, message.c_str(), "Wasp", MB_OK | MB_ICONSTOP);
#else
		// Use zenity for error message on Linux (argv vector, no shell)
		WpTools::Utils::SystemCalls::RunAndWait("zenity", {
			"--error",
			"--title=Wasp",
			"--text=" + message
		});
#endif
	}

	/**
	* Returns the folder that contains the engine resources ("Data"), searched
	* from the given folder upwards.
	*
	* The editor is deployed next to its resources (Build/<config>/Wasp with
	* Build/<config>/Data), but the executable is also produced inside
	* Bin/<config>/<project>, from where the resources live a few levels up.
	*
	* @param p_startFolder Folder to start the search from
	* @param p_maxDepth Maximum number of parent folders to inspect
	*/
	std::filesystem::path FindResourceRoot(const std::filesystem::path& p_startFolder, int p_maxDepth)
	{
		std::error_code errorCode;
		std::filesystem::path candidate = p_startFolder;

		for (int depth = 0; depth <= p_maxDepth && !candidate.empty(); ++depth)
		{
			if (std::filesystem::is_directory(candidate / "Data", errorCode))
				return candidate;

			candidate = candidate.parent_path();
		}

		return {};
	}

	/**
	* When Wasp is launched, the engine resources must be resolved from the
	* executable path instead of relying on the current working directory:
	* shortcuts, launchers and absolute paths started from the repository root
	* would otherwise fail to find Data/.
	*
	* The current directory is left untouched when no resource folder can be
	* found next to the executable (e.g. debugging from an IDE that points the
	* working directory at the deployed resources).
	*/
	void UpdateWorkingDirectory()
	{
		const auto executablePath = WpTools::Utils::SystemCalls::GetExecutablePath();
		if (executablePath.empty())
		{
			WPLOG_WARNING("Unable to resolve the executable path; keeping the current working directory.");
			return;
		}

		const auto resourceRoot = FindResourceRoot(executablePath.parent_path(), 2);
		if (resourceRoot.empty())
		{
			std::error_code errorCode;
			if (std::filesystem::is_directory(std::filesystem::current_path(errorCode) / "Data", errorCode))
				return;

			WPLOG_WARNING("No \"Data\" folder found next to the executable or in the current working directory.");
			return;
		}

		std::error_code errorCode;
		std::filesystem::current_path(resourceRoot, errorCode);
		if (errorCode)
		{
			WPLOG_WARNING("Failed to set the working directory to \"" + resourceRoot.string() + "\": " + errorCode.message());
		}
	}

	bool TryRun(const std::filesystem::path& projectPath)
	{
		/* Reported by the windowing device when the platform/GPU cannot be
		 * used (see Device::ErrorEvent) */
		const auto errorListenerId = WpWindowing::Context::Device::ErrorEvent +=
			[](WpWindowing::Context::EDeviceError, std::string p_errorMessage)
			{
				ShowErrorDialog(p_errorMessage);
			};

		std::unique_ptr<WpEditor::Core::Application> app;

		try
		{
			app = std::make_unique<WpEditor::Core::Application>(projectPath);
		}
		catch (const std::exception& p_exception)
		{
			WpWindowing::Context::Device::ErrorEvent -= errorListenerId;

			/* Driver initialization failures are fatal and already logged with
			 * the failing Vulkan call: report them instead of exiting silently. */
			WPLOG_ERROR(std::string("Failed to initialize the editor: ") + p_exception.what());
			ShowErrorDialog(p_exception.what());
			return false;
		}
		catch (...)
		{
			WpWindowing::Context::Device::ErrorEvent -= errorListenerId;
			WPLOG_ERROR("Failed to initialize the editor: unknown error.");
			return false;
		}

		WpWindowing::Context::Device::ErrorEvent -= errorListenerId;

		if (!app)
			return false;

		app->Run();
		return true;
	}
}

int main(int argc, char** argv)
{
	UpdateWorkingDirectory();

	WpEditor::Settings::EditorSettings::Load();
	WpRendering::Utils::ResourceTracking::TrackResources();

#ifndef WIN32
	if (!WpTools::Utils::SystemCalls::CommandExists("zenity")) {
		WPLOG_ERROR("Zenity is required to run Wasp!");
	}
#endif

	std::optional<std::filesystem::path> projectPath;

	if (argc < 2)
	{
		// No project file given as argument ==> Open the ProjectHub
		try
		{
			WpEditor::Core::ProjectHub hub;

			if (auto result = hub.Run())
			{
				projectPath = result->projectPath;
			}
		}
		catch (const std::exception& p_exception)
		{
			WPLOG_ERROR(std::string("Failed to open the Project Hub: ") + p_exception.what());
			ShowErrorDialog(p_exception.what());
			return EXIT_FAILURE;
		}
	}
	else
	{
		// Project file given as argument ==> Open the project
		projectPath = argv[1];
	}

	if (projectPath)
	{
		if (!WpEditor::Utils::ProjectManagement::IsValidProjectDirectory(projectPath.value()))
		{
			// Invalid project path
			return EXIT_FAILURE;
		}

		// Make sure the project is registered in the project registry
		WpEditor::Utils::ProjectManagement::RegisterProject(projectPath.value());

		if (!TryRun(projectPath.value()))
		{
			return EXIT_FAILURE;
		}
	}

	return EXIT_SUCCESS;
}

#ifdef _WIN32
#ifndef _DEBUG
INT WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, INT nCmdShow)
{
	main(__argc, __argv);
}
#endif
#endif
