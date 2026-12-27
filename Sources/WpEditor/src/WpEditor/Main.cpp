/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <filesystem>

#include <WpEditor/Core/Application.h>
#include <WpEditor/Core/ProjectHub.h>
#include <WpEditor/Settings/EditorSettings.h>
#include <WpEditor/Utils/FileSystem.h>
#include <WpEditor/Utils/ProjectManagement.h>

#include <WpRendering/Utils/Defines.h>
#include <WpRendering/Utils/ResourceTracking.h>

#include <WpTools/Profiling/TracyAllocators.h>
#include <WpTools/Utils/String.h>

#include <WpDebug/Logger.h>

#ifdef _WIN32
#undef APIENTRY
#include "Windows.h"
#else
#include <cstdlib>
#endif

FORCE_DEDICATED_GPU

namespace
{
	/**
	* When Wasp is launched from a project file, we should consider the executable path as
	* the current working directory
	* @param p_executablePath
	*/
	void UpdateWorkingDirectory(const std::string& p_executablePath)
	{
#ifdef _WIN32
		if (!IsDebuggerPresent())
#endif
		{
			std::filesystem::current_path(WpTools::Utils::PathParser::GetContainingFolder(p_executablePath));
		}
	}

	bool TryRun(const std::filesystem::path& projectPath)
	{
		const auto errorEvent = [](WpWindowing::Context::EDeviceError, std::string errMsg) {
			errMsg = "Wasp requires a Vulkan 1.2-capable GPU and driver.\r\n" + errMsg;
#ifdef _WIN32
			MessageBox(0, errMsg.c_str(), "Wasp", MB_OK | MB_ICONSTOP);
#else
			// Use zenity for error message on Linux
			std::string command = "zenity --error --title=\"Wasp\" --text=\"" + errMsg + "\" 2>/dev/null";
			std::system(command.c_str());
#endif
		};

		std::unique_ptr<WpEditor::Core::Application> app;

		try
		{
			auto listenerId = WpWindowing::Context::Device::ErrorEvent += errorEvent;
			app = std::make_unique<WpEditor::Core::Application>(projectPath);
			WpWindowing::Context::Device::ErrorEvent -= listenerId;
		}
		catch (...) {}

		if (app)
		{
			app->Run();
			return true;
		}

		return false;
	}
}

int main(int argc, char** argv)
{
	// UpdateWorkingDirectory(argv[0]);

	WpEditor::Settings::EditorSettings::Load();
	WpRendering::Utils::ResourceTracking::TrackResources();

#ifndef WIN32
	if (std::system("command -v zenity >/dev/null 2>&1") != 0) {
		WPLOG_ERROR("Zenity is required to run Wasp!");
	}
#endif

	std::optional<std::filesystem::path> projectPath;

	if (argc < 2)
	{
		// No project file given as argument ==> Open the ProjectHub
		WpEditor::Core::ProjectHub hub;

		if (auto result = hub.Run())
		{
			projectPath = result->projectPath;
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
