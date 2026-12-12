#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys::web
{
  class RenderElement;
}

namespace krys::web::css::used
{
  /// @brief The side a float goes to in its containing block, after resolving `inline-start` and
  /// `inline-end`.
  enum class FloatSide : uint8
  {
    None = 1 << 0,
    Left = 1 << 1,
    Right = 1 << 2,
  };

  /// @brief The used `float` of @p renderer: its logical side in its containing block's writing mode.
  KRYS_NODISCARD FloatSide Float(const RenderElement &renderer) noexcept;
}
