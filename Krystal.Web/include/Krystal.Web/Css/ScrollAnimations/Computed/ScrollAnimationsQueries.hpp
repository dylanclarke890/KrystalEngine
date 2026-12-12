#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether the box defines or had scroll timelines.
  KRYS_NODISCARD bool HasScrollTimelines(const RenderStyle &style) noexcept;

  /// @brief Whether the box defines or had view timelines.
  KRYS_NODISCARD bool HasViewTimelines(const RenderStyle &style) noexcept;
}
