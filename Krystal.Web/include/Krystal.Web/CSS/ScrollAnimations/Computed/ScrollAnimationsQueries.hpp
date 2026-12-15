#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether the box defines or had scroll timelines.
  KRYS_NODISCARD bool HasScrollTimelines(const ComputedStyle &style) noexcept;

  /// @brief Whether the box defines or had view timelines.
  KRYS_NODISCARD bool HasViewTimelines(const ComputedStyle &style) noexcept;
}
