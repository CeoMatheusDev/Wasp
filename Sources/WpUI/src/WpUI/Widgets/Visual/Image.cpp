/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpUI/Widgets/Visual/Image.h"
#include "WpUI/Internal/Converter.h"

WpUI::Widgets::Visual::Image::Image(uint32_t p_textureID, const WpMaths::FVector2& p_size) :
	textureID{ p_textureID }, size(p_size)
{
	
}

void WpUI::Widgets::Visual::Image::_Draw_Impl()
{
	const ImTextureID imTextureID = Internal::Converter::ToImTextureID(textureID.id);
	if (imTextureID != ImTextureID(0))
		ImGui::Image(imTextureID, Internal::Converter::ToImVec2(size));
}
