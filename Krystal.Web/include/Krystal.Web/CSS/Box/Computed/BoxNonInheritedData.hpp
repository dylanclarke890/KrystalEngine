#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Box/Computed/Margin.hpp"
#include "Krystal.Web/CSS/Box/Computed/MarginTrim.hpp"
#include "Krystal.Web/CSS/Box/Computed/Padding.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Box Model's properties, none of which are inherited.
  struct BoxNonInheritedData
  {
    MarginBox Margin {InitialMarginTop()};
    PaddingBox Padding {InitialPaddingTop()};
    computed::MarginTrim MarginTrim {InitialMarginTrim()};

    KRYS_NODISCARD bool operator==(const BoxNonInheritedData &) const noexcept = default;
  };
}
