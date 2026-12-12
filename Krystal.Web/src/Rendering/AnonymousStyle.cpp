#include "Krystal.Web/Rendering/AnonymousStyle.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/Inheritance.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"

namespace krys::web
{
  css::ComputedStyle CreateAnonymousStyleWithDisplay(const css::ComputedStyle &parentStyle,
                                                     css::computed::Display display) noexcept
  {
    auto style = css::ComputedStyle::Create();
    css::Inheritance::Inherit(style, parentStyle);
    css::Inheritance::InheritUnicodeBidi(style, parentStyle);
    style.SetDisplay(display);
    return style;
  }

  css::ComputedStyle CreateStyleInheritingFromPseudoStyle(const css::ComputedStyle &pseudoStyle) noexcept
  {
    krys_debug_assert(pseudoStyle.GetPseudoElementType() == css::PseudoElementType::Before
                      || pseudoStyle.GetPseudoElementType() == css::PseudoElementType::After);
    auto style = css::ComputedStyle::Create();
    css::Inheritance::Inherit(style, pseudoStyle);
    return style;
  }
}
