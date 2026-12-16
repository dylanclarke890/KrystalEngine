#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextGroupAlign.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Text's properties that aren't inherited.
  struct TextNonInheritedData
  {
    computed::TextGroupAlign TextGroupAlign {InitialTextGroupAlign()};

    KRYS_NODISCARD bool operator==(const TextNonInheritedData &) const noexcept = default;
  };
}
