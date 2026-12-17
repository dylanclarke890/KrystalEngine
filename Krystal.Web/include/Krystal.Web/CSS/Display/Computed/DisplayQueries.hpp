#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief What `display: contents` computes to on @p element, or on a pseudo-element if it's null: `block`
  /// on the document element and in the top layer, and `none` where a box can't be replaced by its contents.
  /// @see https://drafts.csswg.org/css-display-4/#unbox
  KRYS_NODISCARD Display DisplayForContents(const ComputedStyle &style, const Element *element,
                                            bool isDocumentElement) noexcept;

  /// @brief Whether a box is blockified for what it is itself: a float, out of flow, or the document
  /// element's.
  /// @see https://drafts.csswg.org/css-display-4/#transformations
  KRYS_NODISCARD bool IsBlockified(const ComputedStyle &style, bool isDocumentElement) noexcept;

  /// @brief Whether a box is inlinified for being in a ruby container or an internal ruby box.
  /// @see https://drafts.csswg.org/css-ruby-1/#anon-gen-inlinize
  KRYS_NODISCARD bool IsInlinifiedByRuby(const ComputedStyle &style,
                                         const ComputedStyle &parentBoxStyle) noexcept;

  /// @brief Whether an inline box computes to an inline block, for having another writing mode than its
  /// parent.
  /// @see https://drafts.csswg.org/css-writing-modes-4/#block-flow
  KRYS_NODISCARD bool IsInlineBlockForWritingMode(const ComputedStyle &style,
                                                  const ComputedStyle &parentStyle) noexcept;
}
