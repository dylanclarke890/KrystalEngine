#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TableLayout.hpp"

namespace krys::web::css::computed
{
  struct TablesNonInheritedData
  {
    computed::TableLayout TableLayout {InitialTableLayout()};

    KRYS_NODISCARD bool operator==(const TablesNonInheritedData &) const noexcept = default;
  };
}
