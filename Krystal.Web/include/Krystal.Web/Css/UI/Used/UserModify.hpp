#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/UI/Computed/UserModify.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `-internal-user-modify`: read-only for an inert element.
  KRYS_NODISCARD computed::UserModify UserModify(const ComputedStyle &style) noexcept;
}
