#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Gaps/Computed/GapGutter.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Gaps' properties, none of which are inherited.
  struct GapsNonInheritedData
  {
    GapGutter ColumnGap {InitialColumnGap()};
    GapGutter RowGap {InitialRowGap()};

    KRYS_NODISCARD bool operator==(const GapsNonInheritedData &) const noexcept = default;
  };
}
