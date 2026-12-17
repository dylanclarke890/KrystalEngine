#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareNonInheritedData.hpp"

namespace krys::web::css::computed
{
  struct NonInheritedData
  {
    DataRef<RareNonInheritedData> RareData;

    KRYS_NODISCARD bool operator==(const NonInheritedData &) const noexcept = default;
  };
}
