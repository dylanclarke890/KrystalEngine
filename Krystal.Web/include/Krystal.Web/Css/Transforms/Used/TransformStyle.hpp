#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformStyle.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `transform-style`: `flat` where a grouping property forces it.
  KRYS_NODISCARD computed::TransformStyle TransformStyle(const ComputedStyle &style) noexcept;

  /// @brief Whether the box's children are kept in its 3D space: its used `transform-style` is `preserve-3d`.
  KRYS_NODISCARD bool Preserves3D(const ComputedStyle &style) noexcept;
}
