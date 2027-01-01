#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web
{
  class Document;
  class Element;
}

namespace krys::web::css
{
  class ComputedStyle;

  /// @brief The axes that a box with @p style, whose containing block has @p containingWritingMode, follows
  /// its default anchor in as that's scrolled: those it's positioned by it in.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#compensate-for-scroll
  KRYS_NODISCARD EnumSet<BoxAxis> ScrollCompensatedAxes(const ComputedStyle &style,
                                                        WritingMode containingWritingMode) noexcept;

  /// @brief How far the default anchor of @p anchored had been scrolled, in its containing block, when that
  /// was last positioned by it.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#remembered-scroll-offset
  KRYS_NODISCARD LayoutSize RememberedAnchorScrollOf(const Element &anchored) noexcept;

  /// @brief Remembers how far the default anchor of @p anchored is scrolled now, to position it by.
  void RememberAnchorScroll(const Element &anchored) noexcept;

  /// @brief After something in @p document has scrolled, has the boxes that followed their anchors out of
  /// their containing blocks try their fallbacks, and those whose `position-visibility` it changes restyled.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#scroll
  void InvalidateAnchoredAfterScroll(const Document &document) noexcept;
}
