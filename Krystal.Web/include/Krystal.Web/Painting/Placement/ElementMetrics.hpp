#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::layout
{
  struct BoxFragment;
}

namespace krys::web::painting
{
  class FragmentPlacement;

  /// @brief The first of @p element's fragments if they're a block-level or atomic inline-level box's, or
  /// what a `<foreignObject>` holds; null if it has none.
  KRYS_NODISCARD const layout::BoxFragment *BoxFragmentOf(const FragmentPlacement &placement,
                                                          const Element &element) noexcept;

  /// @brief The element that @p element's offsets are from: the nearest around it, in the flat tree, that's
  /// the containing block of absolutely positioned boxes, the body, or for a box that isn't positioned a
  /// table or cell; or null for the root, the body and boxes fixed to the viewport.
  /// @see https://drafts.csswg.org/cssom-view/#dom-htmlelement-offsetparent
  KRYS_NODISCARD Element *OffsetParentOf(const FragmentPlacement &placement, const Element &element) noexcept;

  /// @brief Where @p element's box is from its offset parent's padding box, or from the document's top left.
  /// @see https://drafts.csswg.org/cssom-view/#dom-htmlelement-offsettop
  KRYS_NODISCARD LayoutPoint OffsetPositionOf(const FragmentPlacement &placement,
                                              const Element &element) noexcept;

  /// @brief The size of @p element's border box, or for an inline box, of what's around all its fragments.
  /// @see https://drafts.csswg.org/cssom-view/#dom-htmlelement-offsetwidth
  KRYS_NODISCARD LayoutSize OffsetSizeOf(const FragmentPlacement &placement, const Element &element) noexcept;

  /// @brief @p element's padding box less its scrollbars, from its border box's top left, or null if it has
  /// no box or an inline one.
  /// @see https://drafts.csswg.org/cssom-view/#dom-element-clienttop
  KRYS_NODISCARD Maybe<LayoutRect> ClientBoxOf(const FragmentPlacement &placement,
                                               const Element &element) noexcept;

  /// @brief The size of @p element's content box, or null if it has no box or an inline one.
  KRYS_NODISCARD Maybe<LayoutSize> ContentSizeOf(const FragmentPlacement &placement,
                                                 const Element &element) noexcept;

  /// @brief What @p element's content can be scrolled over, relative to its border box, or null if it has no
  /// box of its own: its client box, and what overflows it past its ends.
  /// @see https://drafts.csswg.org/cssom-view/#scrolling-area
  KRYS_NODISCARD Maybe<LayoutRect> ScrollAreaOf(const FragmentPlacement &placement,
                                                const Element &element) noexcept;

  /// @brief The size of @p element's scrolling area, or null if it has no box or an inline one.
  /// @see https://drafts.csswg.org/cssom-view/#scrolling-area
  KRYS_NODISCARD Maybe<LayoutSize> ScrollSizeOf(const FragmentPlacement &placement,
                                                const Element &element) noexcept;
}
