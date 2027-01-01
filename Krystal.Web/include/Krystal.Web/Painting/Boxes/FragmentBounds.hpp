#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"

namespace krys::web::painting
{
  /// @brief The border box that the `filter` of @p positioned, whose own is @p borderBox, is relative to:
  /// that, or its first piece's if it's an inline box.
  KRYS_NODISCARD LayoutRect FilteredBorderBox(const PositionedFragment &positioned,
                                              const LayoutRect &borderBox) noexcept;

  /// @brief A rectangle around what's painted of @p positioned, whose border box is @p borderBox in the
  /// space its transform takes it from, and the layers in it, before its filter.
  LayoutRect FragmentLayerBounds(const PositionedFragment &positioned, const LayoutRect &borderBox,
                                 const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

  /// @brief A rectangle around all that's painted of @p positioned, whose border box is @p borderBox, but for
  /// its transform and what clips it from around it.
  KRYS_NODISCARD LayoutRect PositionedContentBounds(const PositionedFragment &positioned,
                                                    const LayoutRect &borderBox,
                                                    const FragmentPaintScope &scope,
                                                    float deviceScaleFactor) noexcept;

  /// @brief A rectangle around all that's painted of @p positioned: in its transform, filter and clips.
  KRYS_NODISCARD LayoutRect PositionedFragmentBounds(const PositionedFragment &positioned,
                                                     const FragmentPaintScope &scope,
                                                     float deviceScaleFactor) noexcept;

  /// @brief Finds the `PaintedBounds` of @p fragment, its lines and everything in it, so that painting can
  /// leave out what doesn't show. Those that have been found are left as they are, but for the fragments of
  /// @p restyled: the boxes styled differently since, and those they're in.
  void RecordPaintedBounds(layout::BoxFragment &fragment,
                           const HashSet<const layout::Box *> &restyled = {}) noexcept;

  /// @brief Whether nothing of @p fragment, whose border box is at @p location, or of what's in it but for
  /// the layers there, is painted in @p visible.
  KRYS_NODISCARD bool IsPaintedOutside(const layout::BoxFragment &fragment, LayoutPoint location,
                                       const LayoutRect &visible) noexcept;

  /// @brief Whether @p fragment, whose border box is at @p location, or what's in it but for the layers
  /// there, may paint anything in @p rect: unlike IsPaintedOutside, it leaves out what only comes close.
  KRYS_NODISCARD bool MayPaintIn(const layout::BoxFragment &fragment, LayoutPoint location,
                                 const LayoutRect &rect) noexcept;

  /// @brief The same of the text and inline boxes on @p line of @p fragment.
  KRYS_NODISCARD bool MayPaintIn(const layout::BoxFragment &fragment, const layout::LineFragment &line,
                                 LayoutPoint location, const LayoutRect &rect) noexcept;

  /// @brief The children of @p fragment, whose content is at @p offset, from the first to the last that may
  /// be painted in @p visible with the flow it's in: not all of those between are. If a scroll container
  /// whose content a layer scrolls is on the way, it's all of them, as that has to be come to.
  KRYS_NODISCARD Span<const layout::BoxFragment> ChildrenPaintedIn(const layout::BoxFragment &fragment,
                                                                   LayoutPoint offset,
                                                                   const LayoutRect &visible,
                                                                   const FragmentPaintScope &scope) noexcept;

  /// @brief The same of @p line, whose block container's border box is at @p offset.
  KRYS_NODISCARD bool IsPaintedOutside(const layout::LineFragment &line, LayoutPoint offset,
                                       const LayoutRect &visible) noexcept;

  /// @brief Whether anything on @p line, which is at @p offset, may be painted in @p rect after @p item,
  /// one that's on it. What's before it is under it.
  KRYS_NODISCARD bool MayPaintAfter(const layout::LineFragment &line, const layout::InlineFragment &item,
                                    LayoutPoint offset, const LayoutRect &rect) noexcept;
}
