/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpUI/Types/Color.h"

const WpUI::Types::Color WpUI::Types::Color::Red		= { 1.f, 0.f, 0.f };
const WpUI::Types::Color WpUI::Types::Color::Green		= { 0.f, 1.f, 0.f };
const WpUI::Types::Color WpUI::Types::Color::Blue		= { 0.f, 0.f, 1.f };
const WpUI::Types::Color WpUI::Types::Color::White		= { 1.f, 1.f, 1.f };
const WpUI::Types::Color WpUI::Types::Color::Black		= { 0.f, 0.f, 0.f };
const WpUI::Types::Color WpUI::Types::Color::Grey		= { 0.5f, 0.5f, 0.5f };
const WpUI::Types::Color WpUI::Types::Color::Yellow		= { 1.f, 1.f, 0.f };
const WpUI::Types::Color WpUI::Types::Color::Cyan		= { 0.f, 1.f, 1.f };
const WpUI::Types::Color WpUI::Types::Color::Magenta	= { 1.f, 0.f, 1.f };

WpUI::Types::Color::Color(float p_r, float p_g, float p_b, float p_a) : r(p_r), g(p_g), b(p_b), a(p_a)
{
}

WpUI::Types::Color::Color(WpMaths::FVector3 p_vector) : Color(p_vector.x, p_vector.y, p_vector.z)
{
}

WpUI::Types::Color::Color(WpMaths::FVector4 p_vector) : Color(p_vector.x, p_vector.y, p_vector.z, p_vector.w)
{
}

bool WpUI::Types::Color::operator==(const Color & p_other)
{
	return this->r == p_other.r && this->g == p_other.g && this->b == p_other.b && this->a == p_other.a;
}

bool WpUI::Types::Color::operator!=(const Color & p_other)
{
	return !operator==(p_other);
}
