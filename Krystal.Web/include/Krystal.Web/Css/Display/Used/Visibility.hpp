#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Display/Computed/Visibility.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `visibility`: `hidden` in a subtree hidden until found.
  KRYS_NODISCARD computed::Visibility Visibility(const ComputedStyle &style) noexcept;
}
