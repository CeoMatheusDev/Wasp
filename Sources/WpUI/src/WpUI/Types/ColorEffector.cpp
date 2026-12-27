/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpUI/Types/ColorEffector.h>

WpUI::Types::ColorEffector::ColorEffector(const Color& p_value)
	: m_source(p_value)
{
}

WpUI::Types::ColorEffector::ColorEffector(float p_r, float p_g, float p_b, float p_a)
	: m_source(Color{ p_r, p_g, p_b, p_a })
{
}

WpUI::Types::ColorEffector::ColorEffector(std::reference_wrapper<const Color> p_ref)
	: m_source(p_ref)
{
}

WpUI::Types::ColorEffector WpUI::Types::ColorEffector::Ref(const Color& p_styleColor)
{
	return ColorEffector(std::ref(p_styleColor));
}

WpUI::Types::ColorEffector WpUI::Types::ColorEffector::Ref(const Color& p_styleColor, const Color& p_tint)
{
	ColorEffector effector(std::ref(p_styleColor));
	effector.tint = p_tint;
	return effector;
}

WpUI::Types::Color WpUI::Types::ColorEffector::Resolve() const
{
	const Color* source = nullptr;

	if (std::holds_alternative<Color>(m_source))
		source = &std::get<Color>(m_source);
	else
		source = &std::get<std::reference_wrapper<const Color>>(m_source).get();

	return Color{
		source->r * tint.r,
		source->g * tint.g,
		source->b * tint.b,
		source->a * tint.a
	};
}
