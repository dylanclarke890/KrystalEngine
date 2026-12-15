#include "Krystal.Web/CSS/Tables/Computed/TablesQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool IsFixedTableLayout(const ComputedStyle &style) noexcept
  {
    const auto &width = style.LogicalWidth();
    return style.TableLayout() == TableLayout::Fixed
           && (width.IsSpecified() || width.IsFitContent() || width.IsFillAvailable()
               || width.IsMinContent());
  }
}
