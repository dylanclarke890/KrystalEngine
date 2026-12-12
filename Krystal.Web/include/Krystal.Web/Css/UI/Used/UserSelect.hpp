#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/UI/Computed/UserSelect.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `user-select`: `none` for an inert element, and selectable text where the content is
  /// editable and not dragged as an element.
  KRYS_NODISCARD computed::UserSelect UserSelect(const ComputedStyle &style) noexcept;
}
