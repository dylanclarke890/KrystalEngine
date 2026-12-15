#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether a marker is drawn at the start, middle or end of a path.
  KRYS_NODISCARD bool HasMarkers(const ComputedStyle &style) noexcept;
}
