/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpGame/Core/Application.h>
#include <WpRendering/Utils/Defines.h>
#include <WpTools/Profiling/TracyAllocators.h>

FORCE_DEDICATED_GPU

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
	WpGame::Core::Application app;
	app.Run();

	return EXIT_SUCCESS;
}
