#include "Krystal.Web/Css/Tables/Computed/TablesQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool IsFixedTableLayout(const RenderStyle &style) noexcept
  {
    const auto &width = style.LogicalWidth();
    return style.TableLayout() == TableLayout::Fixed
           && (width.IsSpecified() || width.IsFitContent() || width.IsFillAvailable()
               || width.IsMinContent());
  }
}
