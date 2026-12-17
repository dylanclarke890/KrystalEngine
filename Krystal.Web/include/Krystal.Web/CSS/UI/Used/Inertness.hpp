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
  /// @brief Whether @p element is inert, or else whether its parent is, which @p style has inherited.
  /// @param element The element, or null for a pseudo-element.
  /// @see https://html.spec.whatwg.org/multipage/interaction.html#inert-subtrees
  KRYS_NODISCARD bool IsInert(const ComputedStyle &style, const Element *element) noexcept;
}
