#include "Krystal.Web/Css/Overflow/Computed/OverflowQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool IsOverflowVisible(const ComputedStyle &style) noexcept
  {
    return style.OverflowX() == Overflow::Visible || style.OverflowY() == Overflow::Visible;
  }
}
