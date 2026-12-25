#include "Krystal.Web/BoxLayout/Block/BlockFlow.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFragments.hpp"

namespace krys::web::layout
{
  KRYS_NODISCARD ColumnBreak ColumnBreakOf(css::computed::BreakBetween value) noexcept
  {
    switch (value)
    {
      case css::computed::BreakBetween::Column:      return ColumnBreak::Force;
      case css::computed::BreakBetween::Avoid:
      case css::computed::BreakBetween::AvoidColumn: return ColumnBreak::Avoid;
      default:                                       return ColumnBreak::Auto;
    }
  }
}
