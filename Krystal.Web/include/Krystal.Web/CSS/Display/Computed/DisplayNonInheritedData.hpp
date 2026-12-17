#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"
#include "Krystal.Web/CSS/Display/Computed/Order.hpp"

namespace krys::web::css::computed
{
  struct DisplayNonInheritedData
  {
    computed::Display OriginalDisplay {InitialDisplay()};
    computed::Display EffectiveDisplay {InitialDisplay()};
    computed::Order Order {InitialOrder()};

    KRYS_NODISCARD bool operator==(const DisplayNonInheritedData &) const noexcept = default;
  };
}
