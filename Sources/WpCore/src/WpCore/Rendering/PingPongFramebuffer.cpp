/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <format>

#include <WpCore/Rendering/PingPongFramebuffer.h>

WpCore::Rendering::PingPongFramebuffer::PingPongFramebuffer(std::string_view p_debugName) :
	CircularIterator<WpRendering::Graphics::Framebuffer, 2>(m_framebuffers),
	m_framebuffers{
		WpRendering::Graphics::Framebuffer{std::format("{}PingPong{}", p_debugName, 0)},
		WpRendering::Graphics::Framebuffer{std::format("{}PingPong{}", p_debugName, 1)}
	}
{

}

std::array<WpRendering::Graphics::Framebuffer, 2>& WpCore::Rendering::PingPongFramebuffer::GetFramebuffers()
{
	return m_framebuffers;
}
