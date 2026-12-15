#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys::web
{
  class RenderElement;
}

namespace krys::web::css::used
{
  /// @brief The sides a box clears floats from in its containing block, after resolving `inline-start` and
  /// `inline-end`.
  enum class ClearSide : uint8
  {
    None,
    Left,
    Right,
    Both,
  };

  /// @brief The used `clear` of @p renderer: its logical side in its containing block's writing mode.
  KRYS_NODISCARD ClearSide Clear(const RenderElement &renderer) noexcept;
}
