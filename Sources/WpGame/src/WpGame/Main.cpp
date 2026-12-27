/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cstdlib>
#include <exception>
#include <string>

#include <WpGame/Core/Application.h>
#include <WpRendering/Utils/Defines.h>
#include <WpTools/Profiling/TracyAllocators.h>

#include <WpDebug/Logger.h>

FORCE_DEDICATED_GPU

namespace
{
	/**
	* Creates and runs the game application.
	*
	* Graphics initialization failures are reported (and logged with the
	* failing Vulkan call) instead of terminating without a message.
	*/
	int RunGame()
	{
		try
		{
			WpGame::Core::Application app;
			app.Run();
		}
		catch (const std::exception& p_exception)
		{
			WPLOG_ERROR(std::string("Failed to initialize the game runtime: ") + p_exception.what());
			return EXIT_FAILURE;
		}
		catch (...)
		{
			WPLOG_ERROR("Failed to initialize the game runtime: unknown error.");
			return EXIT_FAILURE;
		}

		return EXIT_SUCCESS;
	}
}

#ifdef _DEBUG
int main()
#else
	#ifdef _WIN32
		#undef APIENTRY
		#include "Windows.h"
		INT WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, INT nCmdShow)
	#else
		int main()
	#endif
#endif
{
	return RunGame();
}
