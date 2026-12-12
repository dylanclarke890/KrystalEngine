#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether the box is transformed by `transform` or an offset path.
  KRYS_NODISCARD bool HasTransform(const ComputedStyle &style) noexcept;

  /// @brief Whether a transform-related property (the transform properties, `transform-style: preserve-3d` or
  /// `perspective`) makes the box transformed, by its computed values: what decides containing blocks.
  KRYS_NODISCARD bool HasTransformRelatedProperty(const ComputedStyle &style) noexcept;

  /// @brief Whether a property that makes up the transform is set: `transform`, an offset path, `rotate`,
  /// `scale` or `translate`.
  KRYS_NODISCARD bool AffectsTransform(const ComputedStyle &style) noexcept;
}
