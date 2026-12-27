/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <tracy/Tracy.hpp>

#include <WpEditor/Core/Application.h>
#include <WpTools/Time/Clock.h>

WpEditor::Core::Application::Application(const std::filesystem::path& p_projectFolder) :
	m_context(p_projectFolder),
	m_editor(m_context)
{
}

WpEditor::Core::Application::~Application()
{
}

void WpEditor::Core::Application::Run()
{
	WpTools::Time::Clock clock;

	while (IsRunning())
	{
		m_editor.PreUpdate();
		m_editor.Update(clock.GetDeltaTime());
		m_editor.PostUpdate();
		clock.Update();
		FrameMark;
	}
}

bool WpEditor::Core::Application::IsRunning() const
{
	return !m_context.window->ShouldClose();
}
