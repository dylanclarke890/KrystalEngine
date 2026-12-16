#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TableLayout.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Tables' properties that aren't inherited.
  struct TablesNonInheritedData
  {
    computed::TableLayout TableLayout {InitialTableLayout()};

    KRYS_NODISCARD bool operator==(const TablesNonInheritedData &) const noexcept = default;
  };
}
