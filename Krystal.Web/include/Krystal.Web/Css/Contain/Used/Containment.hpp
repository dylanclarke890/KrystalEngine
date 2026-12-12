#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class Element;
  class RenderStyle;
}

namespace krys::web::css::used
{
  // Whether a kind of containment applies to an element's box, which depends on the element (whether it's
  // replaced, and relevant to the user) as well as its style.
  // https://drafts.csswg.org/css-contain-2/#containment-types

  KRYS_NODISCARD bool ShouldApplyLayoutContainment(const RenderStyle &style, const Element &element) noexcept;

  KRYS_NODISCARD bool ShouldApplySizeContainment(const RenderStyle &style, const Element &element) noexcept;

  KRYS_NODISCARD bool ShouldApplyInlineSizeContainment(const RenderStyle &style,
                                                       const Element &element) noexcept;

  KRYS_NODISCARD bool ShouldApplyStyleContainment(const RenderStyle &style, const Element &element) noexcept;

  KRYS_NODISCARD bool ShouldApplyPaintContainment(const RenderStyle &style, const Element &element) noexcept;

  /// @brief Whether the element's contents are skipped by `content-visibility`.
  // https://drafts.csswg.org/css-contain-2/#skips-its-contents
  KRYS_NODISCARD bool IsSkippedContentRoot(const RenderStyle &style, const Element &element) noexcept;
}
