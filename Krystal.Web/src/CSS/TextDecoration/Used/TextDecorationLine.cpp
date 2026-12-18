#include "Krystal.Web/CSS/TextDecoration/Used/TextDecorationLine.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"

namespace krys::web::css::used
{
  bool InheritsTextDecorationLines(const ComputedStyle &style, const Element *element) noexcept
  {
    // FIXME: The controls of media elements shouldn't be decorated, once there are any.

    if (style.UsedFloat() != computed::Float::None || computed::IsOutOfFlow(style.Position()))
    {
      return false;
    }

    switch (style.Display())
    {
      case computed::Display::InlineBlock:
      case computed::Display::InlineFlex:
      case computed::Display::InlineGrid:
      case computed::Display::InlineGridLanes:
      case computed::Display::InlineTable:     return false;
      default:                                 break;
    }

    // An outermost <svg> is an atomic inline.
    const auto *svgElement = DynamicDowncast<SVGElement>(element);
    return !svgElement || !svgElement->IsOutermostSVGSVGElement();
  }
}
