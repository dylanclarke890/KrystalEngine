#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContentVisibility.hpp"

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
  /// @brief The used `content-visibility`: the element's own value if it skips its contents, or else its
  /// ancestors', which @p style has inherited.
  /// @param element The element, or null for a pseudo-element.
  KRYS_NODISCARD computed::ContentVisibility ContentVisibility(const ComputedStyle &style,
                                                               const ComputedStyle &parentStyle,
                                                               const Element *element) noexcept;
}
