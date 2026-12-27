/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <tracy/Tracy.hpp>

#include <WpGame/Core/Application.h>
#include <WpTools/Time/Clock.h>

WpGame::Core::Application::Application() :
	m_game(m_context)
{

}

WpGame::Core::Application::~Application()
{
}

void WpGame::Core::Application::Run()
{
	WpTools::Time::Clock clock;

	while (IsRunning())
	{
		m_game.PreUpdate();
		m_game.Update(clock.GetDeltaTime());
		m_game.PostUpdate();
		clock.Update();
		FrameMark;
	}
}

bool WpGame::Core::Application::IsRunning() const
{
	return !m_context.window->ShouldClose();
}
