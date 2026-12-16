#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/WillChange/Computed/WillChange.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Will Change's properties, none of which are inherited.
  struct WillChangeNonInheritedData
  {
    computed::WillChange WillChange {InitialWillChange()};

    KRYS_NODISCARD bool operator==(const WillChangeNonInheritedData &) const noexcept = default;
  };
}
