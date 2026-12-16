#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Content/Computed/Content.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Generated Content's properties that aren't inherited.
  struct ContentNonInheritedData
  {
    computed::Content Content {InitialContent()};

    KRYS_NODISCARD bool operator==(const ContentNonInheritedData &) const noexcept = default;
  };
}
