#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Break/Computed/Orphans.hpp"
#include "Krystal.Web/CSS/Break/Computed/Widows.hpp"

namespace krys::web::css::computed
{
  struct BreakInheritedData
  {
    computed::Orphans Orphans {InitialOrphans()};
    computed::Widows Widows {InitialWidows()};

    KRYS_NODISCARD bool operator==(const BreakInheritedData &) const noexcept = default;
  };
}
