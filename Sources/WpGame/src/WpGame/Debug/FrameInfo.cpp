/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#ifdef _DEBUG

#include <format>

#include <WpGame/Debug/FrameInfo.h>

WpGame::Debug::FrameInfo::FrameInfo(WpWindowing::Window& p_window) :
	m_window(p_window),
	m_batchText(CreateWidget<WpUI::Widgets::Texts::TextColored>("", WpUI::Types::Color::Yellow)),
	m_instanceText(CreateWidget<WpUI::Widgets::Texts::TextColored>("", WpUI::Types::Color::Yellow)),
	m_polyText(CreateWidget<WpUI::Widgets::Texts::TextColored>("", WpUI::Types::Color::Yellow)),
	m_vertexText(CreateWidget<WpUI::Widgets::Texts::TextColored>("", WpUI::Types::Color::Yellow))
{
	m_defaultHorizontalAlignment = WpUI::Settings::EHorizontalAlignment::LEFT;
	m_defaultVerticalAlignment = WpUI::Settings::EVerticalAlignment::BOTTOM;
	m_defaultPosition.x = static_cast<float>(p_window.GetSize().first) - 10.f;
	m_defaultPosition.y = static_cast<float>(p_window.GetSize().second) - 10.f;
}

void WpGame::Debug::FrameInfo::Update(const WpRendering::Data::FrameInfo& p_frameInfo)
{
	// Workaround for Tracy memory profiler.
	// When using a non-default locale, std::format
	// will call delete on a non-allocated object,
	// resulting in a instrumentation error, interrupting
	// Tracy profiler's execution.
#if defined(TRACY_MEMORY_ENABLE)
	const std::locale loc{ };
#else
	const std::locale loc{ "" };
#endif

	m_batchText.content = std::format(loc, "Batches: {:L}", p_frameInfo.batchCount);
	m_instanceText.content = std::format(loc, "Instances: {:L}", p_frameInfo.instanceCount);
	m_polyText.content = std::format(loc, "Polygons: {:L}", p_frameInfo.polyCount);
	m_vertexText.content = std::format(loc, "Vertices: {:L}", p_frameInfo.vertexCount);

	SetPosition({ 10.0f , static_cast<float>(m_window.GetSize().second) - 10.f });
	SetAlignment(WpUI::Settings::EHorizontalAlignment::LEFT, WpUI::Settings::EVerticalAlignment::BOTTOM);
}

#endif