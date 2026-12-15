#include "Krystal.Web/CSS/Overflow/Computed/OverflowQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool IsOverflowVisible(const ComputedStyle &style) noexcept
  {
    return style.OverflowX() == Overflow::Visible || style.OverflowY() == Overflow::Visible;
  }
}
