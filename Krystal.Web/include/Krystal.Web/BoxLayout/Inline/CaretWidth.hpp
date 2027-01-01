#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys::web
{
  /// @brief How wide the text caret is, in pixels.
  KRYS_NODISCARD constexpr int32 CaretWidth() noexcept
  {
    return 1;
  }
}
