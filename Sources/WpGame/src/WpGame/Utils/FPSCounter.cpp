/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpGame/Utils/FPSCounter.h"

WpGame::Utils::FPSCounter::FPSCounter(WpWindowing::Window& p_window) : m_window(p_window)
{
	m_text.color = WpUI::Types::Color::Yellow;
	m_defaultHorizontalAlignment = WpUI::Settings::EHorizontalAlignment::RIGHT;
	m_defaultPosition = { static_cast<float>(m_window.GetSize().first) - 10.0f , 10.0f };
	m_text.content = "999 FPS";
	ConsiderWidget(m_text, false);
}

void WpGame::Utils::FPSCounter::Update(float p_deltaTime)
{
	m_elapsed += p_deltaTime;

	++m_frames;

	if (m_elapsed >= 0.1f)
	{
		m_text.content = std::to_string(static_cast<int>(1.f / (m_elapsed / static_cast<float>(m_frames)))) + " FPS";
		SetPosition({ static_cast<float>(m_window.GetSize().first) - 10.0f , 10.0f });
		SetAlignment(WpUI::Settings::EHorizontalAlignment::RIGHT, WpUI::Settings::EVerticalAlignment::TOP);

		m_elapsed = 0.f;
		m_frames = 0;
	}
}
