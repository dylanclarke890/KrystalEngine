#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Transitions/Computed/Transitions.hpp"

namespace krys::web::css::computed
{
  struct TransitionsNonInheritedData
  {
    computed::Transitions Transitions {keywords::All {}};

    KRYS_NODISCARD bool operator==(const TransitionsNonInheritedData &) const noexcept = default;
  };
}
