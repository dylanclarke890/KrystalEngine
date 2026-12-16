#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"
#include "Krystal.Web/CSS/Display/Computed/Order.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Display's properties that aren't inherited.
  struct DisplayNonInheritedData
  {
    /// @brief `display` as it was specified, before the style adjuster blockifies or inlinifies it.
    computed::Display OriginalDisplay {InitialDisplay()};
    computed::Display EffectiveDisplay {InitialDisplay()};
    computed::Order Order {InitialOrder()};

    KRYS_NODISCARD bool operator==(const DisplayNonInheritedData &) const noexcept = default;
  };
}
