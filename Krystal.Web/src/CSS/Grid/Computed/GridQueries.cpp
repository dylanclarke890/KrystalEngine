#include "Krystal.Web/CSS/Grid/Computed/GridQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  GridAutoFlow::Direction GridAutoFlowDirection(const ComputedStyle &style) noexcept
  {
    using Direction = GridAutoFlow::Direction;

    auto direction = style.GridAutoFlow().GetDirection();
    if (direction != Direction::Normal)
    {
      return direction;
    }

    // FIXME: The working group hasn't settled what `normal` computes to on other display types.
    switch (style.Display())
    {
      case Display::Grid:
      case Display::InlineGrid: return Direction::Row;
      case Display::GridLanes:
      case Display::InlineGridLanes:
        return !style.GridTemplateRows().IsNone() && style.GridTemplateColumns().IsNone() ? Direction::Column
                                                                                          : Direction::Row;
      default: return direction;
    }
  }
}
