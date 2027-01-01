#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"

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
  /// @brief The scroll containers whose content layers can scroll, and the canvases that layers can show.
  struct LayeredScrollers
  {
    HashSet<const layout::BoxFragment *> Fragments;

    /// @brief The canvases, which the GPU draws.
    HashSet<const layout::BoxFragment *> Canvases;

    /// @brief What's painted with the flow that those are in, and has them in it: it's painted, if there's
    /// nothing else of it to, so that which layers there are doesn't depend on how much is.
    HashSet<const layout::BoxFragment *> Around;

    /// @brief The fragments that those of both are children of.
    HashSet<const layout::BoxFragment *> Parents;

    /// @brief What clips one with the flow it's in, and where that is from it if neither is scrolled.
    struct Clip
    {
      const layout::BoxFragment *Fragment;
      LayoutSize Distance;
    };

    /// @brief Those of each in anything that clips, outermost first.
    HashMap<const layout::BoxFragment *, SmallList<Clip, 2>> Clips;

    /// @brief The boxes that were looked for, and those around them.
    HashSet<const layout::Box *> Boxes;
    HashSet<const layout::Box *> BoxesAround;

    /// @brief A rectangle around where something in the flow could be over one of those: what's painted
    /// outside of it makes no difference.
    LayoutRect Reach;

    /// @brief Forgets all of them, but keeps the memory for the next.
    void Clear() noexcept;

    /// @brief Whether the same ones are found, in the same fragments. Only for assertions.
    KRYS_NODISCARD bool IsSame(const LayeredScrollers &other) const noexcept;
  };

  /// @brief Finds those of @p scrollers, scroll containers in @p root, laid out from @p tree, whose content
  /// can be painted in one go: with nothing in the flow around them over them, as that's painted before and
  /// after it. The layers in them, which may go between other boxes, are painted for layers of their own.
  // FIXME: Those on lines, in columns, or in what else clips its overflow.
  /// @param found What's found, in place of what's in it.
  void FindLayeredScrollers(const layout::BoxTree &tree, const layout::BoxFragment &root,
                            Span<const layout::Box *const> scrollers, LayeredScrollers &found) noexcept;

  /// @brief Whether @p fragment is painted however little of it shows, for the scroll containers in it.
  KRYS_NODISCARD bool HoldsLayeredScroller(const layout::BoxFragment &fragment,
                                           const FragmentPaintScope &scope) noexcept;

  /// @brief Whether a layer scrolls what's in @p fragment, painted into @p context.
  KRYS_NODISCARD bool ScrollsOnLayer(const GraphicsContext &context, const layout::BoxFragment &fragment,
                                     const FragmentPaintScope &scope) noexcept;

  /// @brief The outermost of the scroll containers with @p clips, those around a layer that's painted into
  /// @p context, whose content layers scroll, or null if there are none.
  KRYS_NODISCARD const layout::BoxFragment *LayeredScrollerAround(const GraphicsContext &context,
                                                                  Span<const FragmentOverflowClip> clips,
                                                                  const FragmentPaintScope &scope) noexcept;

  /// @brief What to paint what a layer scrolls into, as if it isn't scrolled.
  struct LayeredScrollerContent
  {
    GraphicsContext &Context;
    FragmentPaintScope Scope;
  };

  /// @brief What clips the scroll container or canvas @p fragment, at @p offset, with the flow it's in.
  KRYS_NODISCARD List<FragmentOverflowClip> FlowClipsOf(const layout::BoxFragment &fragment,
                                                        LayoutPoint offset,
                                                        const FragmentPaintScope &scope) noexcept;

  /// @brief What clips a layer of a scroll container in @p scope, but for that: the view, what clips the
  /// layers around it, and @p clips.
  KRYS_NODISCARD SmallList<RoundedRect, 2> ClipsAroundLayer(Span<const FragmentOverflowClip> clips,
                                                            const FragmentPaintScope &scope,
                                                            float deviceScaleFactor) noexcept;

  /// @brief Has what's painted next be in @p fragment, whose border box is at @p offset, for a layer to
  /// scroll, until LeaveOwn or LeaveScroller of @p scope 's pieces.
  /// Its layers are clipped by @p around too, those of ClipsAroundLayer.
  KRYS_NODISCARD LayeredScrollerContent EnterLayeredScroller(const layout::BoxFragment &fragment,
                                                             LayoutPoint offset,
                                                             SmallList<RoundedRect, 2> around,
                                                             const FragmentPaintScope &scope,
                                                             float deviceScaleFactor) noexcept;

  /// @brief How far a layer moves what's @p scrolled: by whole pixels of the device, or all of it would blur.
  KRYS_NODISCARD SizeF LayerScrollOffset(LayoutSize scrolled, float deviceScaleFactor) noexcept;

  /// @brief How far a layer moves a sticky box that's to move by @p stuckBy in what's scrolled by @p
  /// scrolled: so that it's still in the view while it's stuck, whatever pixels that's rounded to.
  KRYS_NODISCARD SizeF LayerStickyOffset(LayoutSize stuckBy, LayoutSize scrolled,
                                         float deviceScaleFactor) noexcept;

  /// @brief Paints the content of @p fragment, whose border box is at @p offset, for a layer to scroll, and
  /// its scrollbars for another.
  void PaintLayeredScroller(const layout::BoxFragment &fragment, LayoutPoint offset,
                            const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;
}
