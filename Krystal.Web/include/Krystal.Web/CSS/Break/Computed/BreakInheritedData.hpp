#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Break/Computed/Orphans.hpp"
#include "Krystal.Web/CSS/Break/Computed/Widows.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Fragmentation's inherited properties.
  struct BreakInheritedData
  {
    computed::Orphans Orphans {InitialOrphans()};
    computed::Widows Widows {InitialWidows()};

    KRYS_NODISCARD bool operator==(const BreakInheritedData &) const noexcept = default;
  };
}
