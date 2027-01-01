#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"

namespace krys::web::painting
{
  /// @brief Whether @p box is an element's in the top layer or its backdrop, which are painted over the page
  /// in their order, whatever their z-indices.
  /// @see https://drafts.csswg.org/css-position-4/#top-layer
  KRYS_NODISCARD bool IsInTopLayer(const layout::Box &box) noexcept;

  /// @brief Whether @p box establishes a stacking context, which paints what's in it as a whole in the one
  /// it's in: the root element's (whose background is the canvas's, and is painted with its borders before
  /// the boxes with negative z-indices), a positioned box with a z-index, or one with
  /// opacity, a transform, a filter, a mask, a clip path, a blend mode, isolation, paint or layout
  /// containment, or a `will-change` for one of them.
  /// @see https://drafts.csswg.org/css-position-4/#stacking-context
  KRYS_NODISCARD bool EstablishesStackingContext(const layout::Box &box) noexcept;

  /// @brief Whether @p box does by its style, whatever it's in, rather than as the root element's or by its
  /// z-index.
  KRYS_NODISCARD bool EstablishesStackingContextByStyle(const layout::Box &box) noexcept;

  /// @brief Whether the backdrops of the boxes in @p box show only what's in it: it's painted as a group.
  /// @see https://drafts.csswg.org/filter-effects-2/#BackdropRootTriggers
  KRYS_NODISCARD bool IsBackdropRoot(const layout::Box &box) noexcept;

  KRYS_NODISCARD bool IsLayerFragment(const layout::BoxFragment &fragment) noexcept;

  /// @brief The outermost inline box painted as a layer that @p box is or is in, below @p container and
  /// @p within, if any.
  KRYS_NODISCARD const layout::Box *OutermostLayerInlineBox(const layout::Box &box,
                                                            const layout::Box &container,
                                                            const layout::Box *within) noexcept;

  /// @brief Whether @p child, under @p fragment, isn't painted now: outside @p layer, if there's one (an
  /// inline box on @p fragment's lines being painted as a layer), or in another one. (A spanner is out of
  /// the inline boxes it's in, as it's out of the columns.)
  KRYS_NODISCARD bool SkipsFlowChild(const layout::BoxFragment &fragment, const layout::BoxFragment &child,
                                     const layout::Box *layer) noexcept;

  /// @brief Whether @p fragment clips its overflow and is painted with the flow it's in, clipping what's in
  /// it in each of its phases.
  KRYS_NODISCARD bool ClipsOverflowInFlow(const layout::BoxFragment &fragment) noexcept;

  KRYS_NODISCARD bool IsFloatFragment(const layout::BoxFragment &fragment) noexcept;

  /// @brief Whether @p box is fixed to the viewport, rather than to a box that contains those that are fixed.
  KRYS_NODISCARD bool IsFixedToViewport(const layout::Box &box) noexcept;

  /// @brief Whether @p box, or one that it's in, is fixed to the viewport.
  KRYS_NODISCARD bool IsInFixedBox(const layout::Box &box) noexcept;

  /// @brief Whether @p fragment paints whole, as if it established a stacking context, with its
  /// container's inline content: an atomic inline-level box's, with its line, or a flex or grid item's.
  /// @see https://drafts.csswg.org/css-flexbox-1/#painting
  /// @see https://drafts.csswg.org/css-grid-2/#z-order
  KRYS_NODISCARD bool IsAtomicFragment(const layout::BoxFragment &fragment) noexcept;

  /// @brief Whether @p fragment is painted on its own, rather than with the block flow it's in: a float, a
  /// positioned box, an atomic inline-level box, or a fieldset's rendered legend.
  KRYS_NODISCARD bool IsPaintedSeparately(const layout::BoxFragment &fragment) noexcept;

  /// @brief The element that @p box is for, or the pseudo-element of one, whose animations change it; or null
  /// if it's no one's.
  KRYS_NODISCARD Maybe<css::Styleable> StyleableOf(const layout::Box &box) noexcept;
}
