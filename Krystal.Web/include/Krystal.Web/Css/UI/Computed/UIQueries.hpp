#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether an outline is drawn: a style other than `none`, and a positive width.
  KRYS_NODISCARD bool HasOutline(const RenderStyle &style) noexcept;
}
