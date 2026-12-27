#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"

namespace krys::web
{
  class GraphicsContext;
}

namespace krys::web::layout
{
  class BoxTree;
  struct BoxFragment;
}

namespace krys::web::painting
{
  struct FragmentPaintScope;

  /// @brief The scroll containers whose content layers can scroll.
  struct LayeredScrollers
  {
    HashSet<const layout::BoxFragment *> Fragments;

    /// @brief What's painted with the flow that those are in, and has them in it: it's painted, if there's
    /// nothing else of it to, so that which layers there are doesn't depend on how much is.
    HashSet<const layout::BoxFragment *> Around;
  };

  /// @brief Finds those of @p scrollers, scroll containers in @p root, laid out from @p tree,
  /// whose content can be painted in one go: with nothing in the flow around them over them, as that's
  /// painted before and after it, and no layers in them, which may go between other boxes.
  // FIXME: Those with layers in them, on lines, in columns, or in what else clips its overflow.
  KRYS_NODISCARD LayeredScrollers FindLayeredScrollers(const layout::BoxTree &tree,
                                                       const layout::BoxFragment &root,
                                                       Span<const layout::Box *const> scrollers) noexcept;

  /// @brief Whether @p fragment is painted however little of it shows, for the scroll containers in it.
  KRYS_NODISCARD bool HoldsLayeredScroller(const layout::BoxFragment &fragment,
                                           const FragmentPaintScope &scope) noexcept;

  /// @brief Whether a layer scrolls what's in @p fragment, painted into @p context.
  KRYS_NODISCARD bool ScrollsOnLayer(const GraphicsContext &context, const layout::BoxFragment &fragment,
                                     const FragmentPaintScope &scope) noexcept;

  /// @brief How far a layer moves what's @p scrolled: by whole pixels of the device, or all of it would blur.
  KRYS_NODISCARD SizeF LayerScrollOffset(LayoutSize scrolled, float deviceScaleFactor) noexcept;

  /// @brief Paints the content of @p fragment, whose border box is at @p offset, for a layer to scroll, and
  /// its scrollbars for another.
  void PaintLayeredScroller(const layout::BoxFragment &fragment, LayoutPoint offset,
                            const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;
}
