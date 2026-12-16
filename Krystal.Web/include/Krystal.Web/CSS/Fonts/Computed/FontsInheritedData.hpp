#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontData.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Fonts' inherited properties.
  struct FontsInheritedData
  {
    DataRef<computed::FontData> FontData {computed::FontData::Create()};

    KRYS_NODISCARD bool operator==(const FontsInheritedData &) const noexcept = default;
  };
}
