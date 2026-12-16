#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Content/Computed/Quotes.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Generated Content's inherited properties.
  struct ContentInheritedData
  {
    computed::Quotes Quotes {InitialQuotes()};

    KRYS_NODISCARD bool operator==(const ContentInheritedData &) const noexcept = default;
  };
}
