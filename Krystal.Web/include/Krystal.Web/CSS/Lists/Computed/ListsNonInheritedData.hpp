#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Lists/Computed/Counters.hpp"

namespace krys::web::css::computed
{
  struct ListsNonInheritedData
  {
    computed::Counters Counters {};

    KRYS_NODISCARD bool operator==(const ListsNonInheritedData &) const noexcept = default;
  };
}
