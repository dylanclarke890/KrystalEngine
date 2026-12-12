#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether @p character is white space that the style collapses.
  KRYS_NODISCARD bool IsCollapsibleWhiteSpace(const ComputedStyle &style, char16_t character) noexcept;

  /// @brief Whether lines may only break after preserved white space, rather than before it.
  KRYS_NODISCARD bool BreakOnlyAfterWhiteSpace(const ComputedStyle &style) noexcept;

  /// @brief Whether words may break where there are otherwise no break opportunities.
  KRYS_NODISCARD bool BreakWords(const ComputedStyle &style) noexcept;
}
