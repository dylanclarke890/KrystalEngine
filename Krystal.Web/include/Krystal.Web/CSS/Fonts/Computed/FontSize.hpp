#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include <algorithm>

namespace krys::web::css::computed
{
  /// @brief The size before zoom and the minimum font size settings, which `ComputedFontSize()` includes.
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-size
  struct FontSize
  {
    computed::Length<NonNegative> Value;

    /// @brief @p size limited to what fonts are used at: 0 (for NaN too) to `MaximumAllowedFontSize`.
    explicit constexpr FontSize(float size) noexcept
        : Value {size > 0 ? std::min(size, MaximumAllowedFontSize) : 0.0f}
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const FontSize &) const noexcept = default;
  };
}
