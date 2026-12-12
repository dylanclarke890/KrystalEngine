#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Display/Computed/Visibility.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `visibility`: `hidden` in a subtree hidden until found.
  KRYS_NODISCARD computed::Visibility Visibility(const RenderStyle &style) noexcept;
}
