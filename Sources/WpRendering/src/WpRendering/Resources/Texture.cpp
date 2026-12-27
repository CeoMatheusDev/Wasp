/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpDebug/Assertion.h>
#include <WpRendering/Resources/Texture.h>

WpRendering::Graphics::Texture& WpRendering::Resources::Texture::GetTexture()
{
	WPASSERT(m_texture != nullptr, "Trying to access a null Texture");
	return *m_texture;
}

WpRendering::Resources::Texture::Texture(const std::string p_path, std::unique_ptr<WpRendering::Graphics::Texture>&& p_texture) : path(p_path)
{
	SetTexture(std::move(p_texture));
}

void WpRendering::Resources::Texture::SetTexture(std::unique_ptr<WpRendering::Graphics::Texture>&& p_texture)
{
	WPASSERT(p_texture != nullptr, "Cannot assign an invalid texture!");
	m_texture = std::move(p_texture);
}
