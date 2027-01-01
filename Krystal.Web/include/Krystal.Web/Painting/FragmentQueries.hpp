#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"

namespace krys::web::painting
{
  /// @brief Finds the fragments of boxes among a fragment's children, each from where the last one was, as
  /// they're mostly asked for in the order they're in, or in reverse.
  class ChildFragmentFinder final
  {
  private:
    const layout::BoxFragment &_fragment;
    size_t _last {0};

  public:
    explicit ChildFragmentFinder(const layout::BoxFragment &fragment) noexcept : _fragment(fragment)
    {
    }

    /// @brief The index of the child for @p box, the one nearest to the last one found if there are several,
    /// or how many children there are if it has none.
    KRYS_NODISCARD size_t IndexOf(const layout::Box &box) noexcept;

    /// @brief The child that `IndexOf` finds, or null.
    KRYS_NODISCARD const layout::BoxFragment *Find(const layout::Box &box) noexcept;
  };

  /// @brief Whether a box with @p style paints itself: its descendants may still, if they're visible.
  KRYS_NODISCARD bool IsFragmentVisible(const css::ComputedStyle &style) noexcept;

  /// @brief What the effects of @p box refer to in SVG, or null if that's nothing.
  KRYS_NODISCARD const layout::SVGEffects *FragmentEffects(const layout::Box &box,
                                                           const FragmentPaintScope &scope) noexcept;

  /// @brief Whether something in @p box blends with what's under it there, but not with what's under @p
  /// box, which is painted as a group for that.
  /// @see https://drafts.csswg.org/compositing-1/#isolatedgroups
  KRYS_NODISCARD bool IsolatesBlending(const layout::Box &box, const FragmentPaintScope &scope) noexcept;

  /// @brief The user space that the SVG clip paths and masks of a box that isn't an SVG element's are laid
  /// out in, and that box in it.
  struct FragmentUserSpace
  {
    /// @brief What takes it to the space the box is in: to its top left, scaled by its zoom.
    AffineTransform Transform;

    RectF Box;
  };

  /// @brief The user space of the effects of a box with @p style and the border box @p borderBox.
  KRYS_NODISCARD FragmentUserSpace UserSpaceOf(const css::ComputedStyle &style, const LayoutRect &borderBox,
                                               float deviceScaleFactor) noexcept;

  /// @brief How far @p box, a scroll container, is scrolled: as a distance its content moves back by.
  KRYS_NODISCARD LayoutSize FragmentScrollOffset(const layout::Box &box,
                                                 const FragmentPaintScope &scope) noexcept;

  /// @brief The used widths of the borders of a box with @p style.
  KRYS_NODISCARD RectEdges<LayoutUnit> FragmentBorderWidths(const css::ComputedStyle &style) noexcept;

  /// @brief The same for @p fragment's box, with what a fieldset's rendered legend adds to them; or a table
  /// cell's part of the collapsed ones.
  KRYS_NODISCARD RectEdges<LayoutUnit> FragmentBorderWidths(const layout::BoxFragment &fragment) noexcept;

  /// @brief The room @p fragment's scrollbars, and past its borders, its rendered legend take from what it
  /// clips its content to.
  KRYS_NODISCARD RectEdges<LayoutUnit> FragmentSpaceInBorders(const layout::BoxFragment &fragment) noexcept;

  /// @brief The box that the transforms of @p fragment's box are relative to, its @p transformBox, relative
  /// to its border box.
  /// @see https://drafts.csswg.org/css-transforms-1/#transform-box
  KRYS_NODISCARD LayoutRect TransformReferenceBoxOf(const layout::BoxFragment &fragment,
                                                    css::computed::TransformBox transformBox) noexcept;

  /// @brief The boxes of @p fragment's box as if columns didn't break it, relative to its border box.
  KRYS_NODISCARD layout::UnbrokenBox UnbrokenBoxOf(const layout::BoxFragment &fragment) noexcept;

  /// @brief The border box of @p fragment's box as if columns didn't break it, @p fragment's being at @p
  /// offset.
  KRYS_NODISCARD LayoutRect UnbrokenBorderBox(const layout::BoxFragment &fragment,
                                              LayoutPoint offset) noexcept;

  /// @brief How far a box's content box, @p boxes.ContentBox, is in from its border box on each side.
  KRYS_NODISCARD RectEdges<LayoutUnit> ContentInsetsOf(const layout::UnbrokenBox &boxes) noexcept;

  /// @brief The padding of @p fragment's box: from its borders, @p border, to its content box.
  KRYS_NODISCARD RectEdges<LayoutUnit> FragmentPadding(const layout::BoxFragment &fragment,
                                                       const RectEdges<LayoutUnit> &border) noexcept;

  /// @brief Clips @p context to what of the borders, backgrounds and shadows of a box that columns break is
  /// @p fragment's, whose border box is @p borderBox: nothing past where they break it.
  /// @see https://drafts.csswg.org/css-break-3/#break-decoration
  void ClipToFragmentPart(GraphicsContext &context, const layout::BoxFragment &fragment,
                          const LayoutRect &borderBox, float deviceScaleFactor) noexcept;
}
