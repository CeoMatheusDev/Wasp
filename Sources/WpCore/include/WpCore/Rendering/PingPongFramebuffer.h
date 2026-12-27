/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <array>

#include <WpRendering/Graphics/Framebuffer.h>
#include <WpTools/Utils/CircularIterator.h>

namespace WpCore::Rendering
{
	/**
	* Convenient ping-pong buffer holding two framebuffers
	*/
	class PingPongFramebuffer : public WpTools::Utils::CircularIterator<WpRendering::Graphics::Framebuffer, 2>
	{
	public:
		/**
		* Create a ping pong buffer
		* @param p_debugName
		*/
		PingPongFramebuffer(std::string_view p_debugName = std::string_view{});

		/**
		* Return the two framebuffers
		*/
		std::array<WpRendering::Graphics::Framebuffer, 2>& GetFramebuffers();

	private:
		std::array<WpRendering::Graphics::Framebuffer, 2> m_framebuffers;
	};
}
