#include "Krystal.Web/Css/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool SpecifiesColumns(const ComputedStyle &style) noexcept
  {
    return !style.ColumnCount().IsAuto() || !style.ColumnWidth().IsAuto();
  }

  bool ColumnRuleIsTransparent(const ComputedStyle &style) noexcept
  {
    const auto &color = style.ColumnRuleColor();
    return color.IsResolvedColor() && color.GetResolvedColor().IsValid()
           && !color.GetResolvedColor().IsVisible();
  }
}
