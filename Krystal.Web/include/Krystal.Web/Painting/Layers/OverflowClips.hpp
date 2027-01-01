#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"

namespace krys::web::painting
{
  /// @brief A box clipping its overflow, at @p BorderBox, or with @p IsClipProperty, an absolutely
  /// positioned box clipping itself and its content by its `clip`.
  struct FragmentOverflowClip
  {
    const layout::Box *Box;

    /// @brief The box's border box, as if columns didn't break it, and if they do, that of the fragment
    /// whose content it clips.
    LayoutRect BorderBox;
    Maybe<LayoutRect> Part {};

    bool IsClipProperty {false};

    /// @brief The room its scrollbars take inside its borders, which its content is clipped out of.
    RectEdges<LayoutUnit> ScrollbarSpace;

    /// @brief How far it's scrolled, which moves what it contains.
    LayoutSize ScrollOffset;
  };

  /// @brief How @p fragment, at @p offset, clips the overflow of its content, moved back by @p
  /// scrollOffset.
  KRYS_NODISCARD FragmentOverflowClip FragmentOverflowClipOf(const layout::BoxFragment &fragment,
                                                             LayoutPoint offset,
                                                             LayoutSize scrollOffset = {}) noexcept;

  /// @brief How @p fragment, at @p offset, clips itself and its content by its box's `clip`.
  KRYS_NODISCARD FragmentOverflowClip FragmentClipPropertyOf(const layout::BoxFragment &fragment,
                                                             LayoutPoint offset) noexcept;

  /// @brief Whether @p box clips itself and its content by its `clip`: absolutely positioned, with one.
  /// @see https://drafts.csswg.org/css-masking-1/#clip-property
  KRYS_NODISCARD bool HasClipProperty(const layout::Box &box) noexcept;

  /// @brief What @p clip leaves: its padding box, less its scrollbars, or everything along an axis whose
  /// overflow is visible while the other's is `clip`; or what `clip` leaves.
  KRYS_NODISCARD LayoutRect FragmentOverflowClipRect(const FragmentOverflowClip &clip) noexcept;

  /// @brief The shapes that @p clip clips to, each of them.
  KRYS_NODISCARD SmallList<RoundedRect, 2> FragmentOverflowClipShapes(const FragmentOverflowClip &clip,
                                                                      float deviceScaleFactor) noexcept;

  /// @brief Clips @p context to what @p clip leaves, a padding box rounded by its inner border radii.
  void ApplyFragmentOverflowClip(GraphicsContext &context, const FragmentOverflowClip &clip,
                                 float deviceScaleFactor) noexcept;

  /// @brief Whether @p clip clips what's painted in @p scope: the viewport doesn't clip part of a page.
  KRYS_NODISCARD bool ClipsPainting(const FragmentOverflowClip &clip,
                                    const FragmentPaintScope &scope) noexcept;

  /// @brief Whether the overflow clip of @p clipping, an ancestor of @p box, clips @p box: unless @p box is
  /// absolutely positioned in a box outside it.
  KRYS_NODISCARD bool OverflowClipApplies(const FragmentOverflowClip &clip, const layout::Box &box) noexcept;

  /// @brief What @p fragment, at @p offset, clips its flow to as a control: the padding box of a text
  /// field, reaching as far as the container of its text and decorations, or of an `input` button, or where
  /// a menu's text goes. Null if it isn't one.
  KRYS_NODISCARD Maybe<LayoutRect> FragmentControlClip(const layout::BoxFragment &fragment,
                                                       LayoutPoint offset,
                                                       const FragmentPaintScope &scope) noexcept;

  /// @brief Clips @p context, once @p stateSaver saves it, to what @p fragment, at @p offset, clips the
  /// phase of its flow about to be painted to, if it does: as a control, or as a box clipping its overflow,
  /// which also moves @p offset by how far it's scrolled.
  void EnterFragmentFlow(GraphicsContext &context, GraphicsContextStateSaver &stateSaver,
                         const layout::BoxFragment &fragment, LayoutPoint &offset,
                         const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;
}
