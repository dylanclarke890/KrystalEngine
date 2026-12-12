#include "Krystal.Web/Css/FillStroke/Computed/FillStrokeQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasPositiveStrokeWidth(const RenderStyle &style) noexcept
  {
    // Without an explicit `stroke-width`, text is stroked with the initial legacy text stroke width of 0.
    return style.HasExplicitlySetStrokeWidth() && style.StrokeWidth().IsPossiblyPositive();
  }
}
