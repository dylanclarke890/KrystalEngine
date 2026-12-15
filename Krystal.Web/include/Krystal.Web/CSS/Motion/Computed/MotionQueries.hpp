#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether `offset-path` isn't `none`.
  KRYS_NODISCARD bool HasOffsetPath(const ComputedStyle &style) noexcept;
}
