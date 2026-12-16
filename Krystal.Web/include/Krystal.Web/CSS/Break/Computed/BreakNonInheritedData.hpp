#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Break/Computed/BoxDecorationBreak.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakBetween.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakInside.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Fragmentation's properties that aren't inherited.
  struct BreakNonInheritedData
  {
    BreakBetween BreakAfter {InitialBreakAfter()};
    BreakBetween BreakBefore {InitialBreakBefore()};
    computed::BreakInside BreakInside {InitialBreakInside()};
    computed::BoxDecorationBreak BoxDecorationBreak {InitialBoxDecorationBreak()};

    KRYS_NODISCARD bool operator==(const BreakNonInheritedData &) const noexcept = default;
  };
}
