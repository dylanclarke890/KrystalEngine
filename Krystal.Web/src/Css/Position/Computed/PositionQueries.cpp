#include "Krystal.Web/Css/Position/Computed/PositionQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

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
}
