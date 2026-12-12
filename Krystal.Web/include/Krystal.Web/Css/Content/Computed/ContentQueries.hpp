#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether the box generates no content: `content: none`, or `normal` on `::before` or `::after`.
  KRYS_NODISCARD bool HasUsedContentNone(const RenderStyle &style) noexcept;

  /// @brief The alternative text given in `content`, or the empty string.
  KRYS_NODISCARD CSSOMString AltFromContent(const RenderStyle &style) noexcept;
}
