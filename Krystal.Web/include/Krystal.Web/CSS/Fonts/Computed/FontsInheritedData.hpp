#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontData.hpp"

namespace krys::web::css::computed
{
  struct FontsInheritedData
  {
    DataRef<computed::FontData> FontData;

    KRYS_NODISCARD bool operator==(const FontsInheritedData &) const noexcept = default;
  };
}
