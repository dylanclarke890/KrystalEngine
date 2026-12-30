#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/Effects/MotionPath.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"

namespace krys::web::painting
{
  /// @brief A box painted as a layer in a stacking context: a box fragment at @p BorderBox, or an inline
  /// box @p InlineBox on the lines of the block container fragment at @p BorderBox; with the overflow
  /// clips of the boxes between it and the stacking context that clip it.
  struct PositionedFragment
  {
    const layout::BoxFragment *Fragment;
    LayoutRect BorderBox;
    const layout::Box *InlineBox;
    int32 ZIndex;
    List<FragmentOverflowClip> Clips;

    /// @brief How far that has it moved, if it's sticky.
    LayoutSize StuckBy {};

    /// @brief Where its parent's `perspective` is seen from, if that has any.
    Maybe<PointF> PerspectiveOrigin {};
  };

  /// @brief Of @p clips, those that clip @p box.
  KRYS_NODISCARD List<FragmentOverflowClip> OverflowClipsFor(const List<FragmentOverflowClip> &clips,
                                                             const layout::Box &box) noexcept;

  /// @brief How far @p box, a layer collected through the boxes clipping @p clips, moves back from where it
  /// was collected: by how far those it's positioned outside of are scrolled, which don't move it.
  LayoutSize UnscrolledOffsetFor(const List<FragmentOverflowClip> &clips, const layout::Box &box) noexcept;

  /// @brief How far @p box moves back from where it was collected for being fixed to the viewport, which
  /// clips it without moving it: by how far the document's scrolled.
  KRYS_NODISCARD LayoutSize ViewportUnscrolledOffsetFor(const layout::Box &box,
                                                        const FragmentPaintScope &scope) noexcept;

  /// @brief Whether there are layers in @p box, a stacking context that @p clips clip, that not all of those
  /// do: absolutely positioned boxes whose containing block is outside what clips it.
  KRYS_NODISCARD bool HasLayersOutsideClips(const List<FragmentOverflowClip> &clips,
                                            const layout::Box &box) noexcept;

  /// @brief The layers under @p fragment, a stacking context at @p offset, or under the inline box @p
  /// inlineBox on its lines, in tree order.
  KRYS_NODISCARD List<PositionedFragment> StackingContextLayers(const layout::BoxFragment &fragment,
                                                                LayoutPoint offset,
                                                                const FragmentPaintScope &scope,
                                                                const layout::Box *inlineBox) noexcept;

  /// @brief The layers of the stacking contexts of what's laid out, kept from one painting of it to the next:
  /// finding them is a walk over all that has any in it.
  class KnownStackingContexts
  {
  public:
    /// @brief The boxes that what's blended in them is isolated by, and where what moves along a path is on
    /// it.
    struct Effects
    {
      HashSet<const layout::Box *> IsolatedBoxes;
      HashMap<const layout::BoxFragment *, MotionPathData> MotionPaths;
      float DeviceScaleFactor {0};
    };

  private:
    struct Context
    {
      LayoutPoint Offset;
      List<PositionedFragment> Layers;
    };

    /// @brief By the context's fragment, and the inline box on its lines that it's of, if it's one's.
    NodeHashMap<Pair<const layout::BoxFragment *, const layout::Box *>, Context> _contexts;
    /// @brief How far things were scrolled as those were found.
    FragmentScrollStates _scrollStates;
    Maybe<Effects> _effects;

  public:
    /// @brief Forgets them, as something that decides which there are, or where, has changed.
    void Forget() noexcept;

    /// @brief Forgets only what's isolated and what moves along paths.
    void ForgetEffects() noexcept;

    /// @brief Those in @p root, found if they aren't known.
    KRYS_NODISCARD const Effects &EffectsIn(const layout::BoxFragment &root,
                                            float deviceScaleFactor) noexcept;

    /// @brief Forgets those that aren't as they were found if things are scrolled as @p scrollStates has it.
    void UpdateScrolled(const FragmentScrollStates &scrollStates) noexcept;

    /// @brief PaintedLayersOf for the scope of the page.
    KRYS_NODISCARD Span<const PositionedFragment>
      LayersOf(const layout::BoxFragment &fragment, LayoutPoint offset, const FragmentPaintScope &scope,
               const layout::Box *inlineBox, List<PositionedFragment> &found) noexcept;
  };

  /// @brief StackingContextLayers in the order that they're painted in, from those that are known if @p scope
  /// has any.
  /// @param found What has them if they aren't.
  KRYS_NODISCARD Span<const PositionedFragment>
    PaintedLayersOf(const layout::BoxFragment &fragment, LayoutPoint offset, const FragmentPaintScope &scope,
                    const layout::Box *inlineBox, List<PositionedFragment> &found) noexcept;
}
