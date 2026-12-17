#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Break/Computed/BoxDecorationBreak.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakBetween.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakInside.hpp"

namespace krys::web::css::computed
{
  struct BreakNonInheritedData
  {
    BreakBetween BreakAfter {InitialBreakAfter()};
    BreakBetween BreakBefore {InitialBreakBefore()};
    computed::BreakInside BreakInside {InitialBreakInside()};
    computed::BoxDecorationBreak BoxDecorationBreak {InitialBoxDecorationBreak()};

    KRYS_NODISCARD bool operator==(const BreakNonInheritedData &) const noexcept = default;
  };
}
