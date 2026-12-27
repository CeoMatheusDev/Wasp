/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpMaths/FVector2.h>

#include "WpUI/Internal/TextureID.h"
#include "WpUI/Types/ColorEffector.h"
#include "WpUI/Widgets/Buttons/AButton.h"

namespace WpUI::Widgets::Buttons
{
	/**
	* Button widget with an image
	*/
	class ButtonImage : public AButton
	{
	public:
		/**
		* Constructor
		* @param p_textureID
		* @param p_size
		*/
		ButtonImage(uint32_t p_textureID, const WpMaths::FVector2& p_size);

	protected:
		void _Draw_Impl() override;

	public:
		bool disabled = false;

		WpUI::Types::ColorEffector background = WpUI::Types::Color{ 0, 0, 0, 0 };
		WpUI::Types::ColorEffector tint = WpUI::Types::Color{ 1, 1, 1, 1 };

		Internal::TextureID textureID;
		WpMaths::FVector2 size;
	};
}