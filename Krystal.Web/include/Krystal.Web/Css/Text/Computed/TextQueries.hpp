#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether @p character is white space that the style collapses.
  KRYS_NODISCARD bool IsCollapsibleWhiteSpace(const RenderStyle &style, char16_t character) noexcept;

  /// @brief Whether lines may only break after preserved white space, rather than before it.
  KRYS_NODISCARD bool BreakOnlyAfterWhiteSpace(const RenderStyle &style) noexcept;

  /// @brief Whether words may break where there are otherwise no break opportunities.
  KRYS_NODISCARD bool BreakWords(const RenderStyle &style) noexcept;
}
