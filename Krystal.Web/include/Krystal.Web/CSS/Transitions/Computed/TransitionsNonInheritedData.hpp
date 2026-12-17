#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Transitions/Computed/Transitions.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Transitions' properties, none of which are inherited.
  struct TransitionsNonInheritedData
  {
    computed::Transitions Transitions {keywords::All {}};

    KRYS_NODISCARD bool operator==(const TransitionsNonInheritedData &) const noexcept = default;
  };
}
