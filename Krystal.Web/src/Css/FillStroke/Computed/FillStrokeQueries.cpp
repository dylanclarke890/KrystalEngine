#include "Krystal.Web/Css/FillStroke/Computed/FillStrokeQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool HasPositiveStrokeWidth(const ComputedStyle &style) noexcept
  {
    // Without an explicit `stroke-width`, text is stroked with the initial legacy text stroke width of 0.
    return style.HasExplicitlySetStrokeWidth() && style.StrokeWidth().IsPossiblyPositive();
  }
}
