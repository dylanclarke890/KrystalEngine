#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/MaxLines.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/Overflow.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowContinue.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/ScrollbarGutter.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/ScrollBehavior.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/TextOverflow.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Overflow's properties that aren't inherited.
  struct OverflowNonInheritedData
  {
    computed::Overflow OverflowX {InitialOverflowX()};
    computed::Overflow OverflowY {InitialOverflowY()};
    computed::TextOverflow TextOverflow {InitialTextOverflow()};
    computed::OverflowContinue OverflowContinue {InitialOverflowContinue()};
    computed::MaxLines MaxLines {InitialMaxLines()};
    computed::ScrollBehavior ScrollBehavior {InitialScrollBehavior()};
    computed::ScrollbarGutter ScrollbarGutter {InitialScrollbarGutter()};

    KRYS_NODISCARD bool operator==(const OverflowNonInheritedData &) const noexcept = default;
  };
}
