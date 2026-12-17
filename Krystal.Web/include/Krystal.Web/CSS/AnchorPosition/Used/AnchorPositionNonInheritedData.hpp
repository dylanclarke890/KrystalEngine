#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"

namespace krys::web::css::used
{
  struct AnchorPositionNonInheritedData
  {
    Maybe<size_t> PositionOptionIndex;

    KRYS_NODISCARD bool operator==(const AnchorPositionNonInheritedData &) const noexcept = default;
  };
}
