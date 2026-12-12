#include "Krystal.Web/Css/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool SpecifiesColumns(const RenderStyle &style) noexcept
  {
    return !style.ColumnCount().IsAuto() || !style.ColumnWidth().IsAuto();
  }

  bool ColumnRuleIsTransparent(const RenderStyle &style) noexcept
  {
    const auto &color = style.ColumnRuleColor();
    return color.IsResolvedColor() && color.GetResolvedColor().IsValid()
           && !color.GetResolvedColor().IsVisible();
  }
}
