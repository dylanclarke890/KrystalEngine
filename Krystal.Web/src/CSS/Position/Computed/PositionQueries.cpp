#include "Krystal.Web/CSS/Position/Computed/PositionQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"

namespace krys::web::css::computed
{
  namespace
  {
    KRYS_NODISCARD bool HasAutoLeftAndRight(const ComputedStyle &style) noexcept
    {
      return style.Left().IsAuto() && style.Right().IsAuto();
    }

    KRYS_NODISCARD bool HasAutoTopAndBottom(const ComputedStyle &style) noexcept
    {
      return style.Top().IsAuto() && style.Bottom().IsAuto();
    }
  }

  bool HasStaticInlinePosition(const ComputedStyle &style, bool horizontal) noexcept
  {
    return horizontal ? HasAutoLeftAndRight(style) : HasAutoTopAndBottom(style);
  }

  bool HasStaticBlockPosition(const ComputedStyle &style, bool horizontal) noexcept
  {
    return horizontal ? HasAutoTopAndBottom(style) : HasAutoLeftAndRight(style);
  }

  Overlay OverlayForElement(const Element *element) noexcept
  {
    return element && element->IsInTopLayer() && !element->NodeDocument().IsPendingTopLayerRemoval(*element)
             ? Overlay::Auto
             : Overlay::None;
  }
}
