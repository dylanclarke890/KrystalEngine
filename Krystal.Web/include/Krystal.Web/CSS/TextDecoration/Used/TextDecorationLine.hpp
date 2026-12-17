#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief Whether the lines that decorate the parent's text also decorate this box's. They don't reach
  /// floats, boxes out of flow, or the contents of atomic inlines.
  /// @param element The element, or null for a pseudo-element.
  /// @see https://drafts.csswg.org/css-text-decor-3/#line-decoration
  KRYS_NODISCARD bool InheritsTextDecorationLines(const ComputedStyle &style,
                                                  const Element *element) noexcept;
}
