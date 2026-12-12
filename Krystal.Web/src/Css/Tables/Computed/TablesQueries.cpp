#include "Krystal.Web/Css/Tables/Computed/TablesQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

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
