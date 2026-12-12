#include "Krystal.Web/Css/Position/Computed/PositionQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  namespace
  {
    KRYS_NODISCARD bool HasAutoLeftAndRight(const RenderStyle &style) noexcept
    {
      return style.Left().IsAuto() && style.Right().IsAuto();
    }

    KRYS_NODISCARD bool HasAutoTopAndBottom(const RenderStyle &style) noexcept
    {
      return style.Top().IsAuto() && style.Bottom().IsAuto();
    }
  }

  bool HasStaticInlinePosition(const RenderStyle &style, bool horizontal) noexcept
  {
    return horizontal ? HasAutoLeftAndRight(style) : HasAutoTopAndBottom(style);
  }

  bool HasStaticBlockPosition(const RenderStyle &style, bool horizontal) noexcept
  {
    return horizontal ? HasAutoTopAndBottom(style) : HasAutoLeftAndRight(style);
  }
}
