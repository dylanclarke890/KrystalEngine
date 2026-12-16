#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"

namespace krys::web::css::used
{
  /// @brief The used values of CSS Anchor Positioning's properties.
  struct AnchorPositionNonInheritedData
  {
    /// @brief Which of `position-try-fallbacks`' options the box is positioned by, if it is by one.
    Maybe<size_t> PositionOptionIndex;

    KRYS_NODISCARD bool operator==(const AnchorPositionNonInheritedData &) const noexcept = default;
  };
}
