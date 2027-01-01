#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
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

  // What anchor positioning asks of the box layout, as it was last laid out.

  /// @brief Whether @p document 's boxes are laid out by the box layout, so that these can be asked.
  KRYS_NODISCARD bool UsesBoxLayoutForAnchors(const Document &document) noexcept;

  /// @brief Where an anchor-positioned box and an anchor are, on the page as it's laid out, with the anchor
  /// where it's scrolled to.
  struct AnchoredGeometry
  {
    /// @brief What the box is positioned in: its containing block's padding box, or its grid area or
    /// `position-area` in that.
    LayoutRect Area;

    /// @brief The bounding rect of the anchor's border boxes.
    LayoutRect Anchor;

    WritingMode ContainingWritingMode;
  };

  /// @brief Where @p anchored and @p anchor are, or null if either isn't laid out.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#anchor-pos
  KRYS_NODISCARD Maybe<AnchoredGeometry> AnchoredGeometryOf(const Element &anchored,
                                                            const Element &anchor) noexcept;

  /// @brief Whether @p a comes before @p b in the flat tree, where a `::before` is the first of what's in its
  /// element and an `::after` the last.
  KRYS_NODISCARD bool PrecedesInFlatTree(const Element &a, const Element &b) noexcept;

  /// @brief Whether @p anchor is laid out before @p anchored, so that it can be its anchor.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#acceptable-anchor-element
  KRYS_NODISCARD bool IsLaidOutBefore(const Element &anchor, const Element &anchored) noexcept;

  /// @brief Whether the same scroll container is the nearest around @p a and @p b.
  KRYS_NODISCARD bool AreInSameScroller(const Element &a, const Element &b) noexcept;

  /// @brief Whether @p anchored is larger than its inset-modified containing block.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#fallback-apply
  KRYS_NODISCARD bool OverflowsItsArea(const Element &anchored) noexcept;

  /// @brief Whether following its anchor has taken @p anchored out of its containing block.
  KRYS_NODISCARD bool HasFollowedOutOfContainingBlock(const Element &anchored) noexcept;

  /// @brief How large the inset-modified containing block of @p anchored would be along @p axis if it had
  /// @p style.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#position-try-order-property
  KRYS_NODISCARD LayoutUnit InsetModifiedSizeWith(const Element &anchored, const ComputedStyle &style,
                                                  BoxAxis axis) noexcept;

  /// @brief The space that scrollbars take in what @p anchored is positioned in, or for the viewport, what
  /// they leave.
  KRYS_NODISCARD Maybe<LayoutSize> ScrollbarSpaceAround(const Element &anchored) noexcept;

  /// @brief Whether the default anchor of @p anchored, or one that it's anchored to itself, is invisible or
  /// clipped by what's between it and the containing block of what it anchors.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#valdef-position-visibility-anchors-visible
  KRYS_NODISCARD bool IsDefaultAnchorHidden(const Element &anchored) noexcept;

  /// @brief Where an anchor is laid out, and the sizes of what boxes anchored to it may be positioned in.
  struct AnchorPlace
  {
    LayoutRect Rect;
    List<LayoutSize> ContainingBlockSizes;

    KRYS_NODISCARD bool operator==(const AnchorPlace &) const noexcept = default;
  };

  KRYS_NODISCARD Maybe<AnchorPlace> AnchorPlaceOf(const Element &anchor) noexcept;
}
