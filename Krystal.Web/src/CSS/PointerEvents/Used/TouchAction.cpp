#include "Krystal.Web/CSS/PointerEvents/Used/TouchAction.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  namespace
  {
    KRYS_NODISCARD bool IsScrollable(computed::Overflow overflow) noexcept
    {
      return overflow == computed::Overflow::Scroll || overflow == computed::Overflow::Auto;
    }
  }

  computed::TouchAction TouchAction(const ComputedStyle &style, const ComputedStyle &parentStyle) noexcept
  {
    auto own = style.TouchAction();
    auto ancestors = IsScrollable(style.OverflowX()) || IsScrollable(style.OverflowY())
                       ? computed::InitialTouchAction()
                       : parentStyle.UsedTouchAction();

    if (own.IsNone() || ancestors.IsNone())
    {
      return keywords::None {};
    }

    // `auto` and `manipulation` allow everything a list can name, so the list is what's shared.
    if (own.IsAuto())
    {
      return ancestors;
    }
    auto ancestorActions = ancestors.TryEnumSet();
    if (!ancestorActions)
    {
      return own;
    }
    auto ownActions = own.TryEnumSet();
    if (!ownActions)
    {
      return ancestors;
    }

    computed::TouchActionValueEnumSet shared {**ownActions & **ancestorActions};
    if (shared.empty())
    {
      return keywords::None {};
    }
    return shared;
  }
}
