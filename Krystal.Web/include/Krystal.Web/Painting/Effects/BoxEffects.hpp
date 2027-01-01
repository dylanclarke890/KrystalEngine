#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"

namespace krys::web::painting
{
  /// @brief Where the backdrop of @p fragment, whose border box is @p borderBox, is filtered: in its border
  /// box, with its corners.
  KRYS_NODISCARD RoundedRect FragmentBackdropRect(const layout::BoxFragment &fragment,
                                                  const LayoutRect &borderBox,
                                                  float deviceScaleFactor) noexcept;

  /// @brief Paints what's behind @p fragment, whose border box is @p borderBox, through its
  /// `backdrop-filter`, in its border box, if it has one: its backdrop root is painted again as far as it.
  /// The backdrops of what's painted for that are left out.
  /// @see https://drafts.csswg.org/filter-effects-2/#BackdropFilterProperty
  void PaintFragmentBackdrop(GraphicsContext &context, const layout::BoxFragment &fragment,
                             const LayoutRect &borderBox, const FragmentPaintScope &scope,
                             float deviceScaleFactor) noexcept;

  /// @brief The boxes a box's clip path can be in: its border box, and the others by their distance from
  /// it.
  struct FragmentClipReference
  {
    LayoutRect BorderBox;
    RectEdges<LayoutUnit> Margin;
    RectEdges<LayoutUnit> Border;

    /// @brief From its border box to its content box.
    RectEdges<LayoutUnit> ContentInsets;
  };

  /// @brief Those of @p fragment's box, @p fragment's border box being @p borderBox, as if columns didn't
  /// break it, or of @p inlineBox on its lines: its first piece's, as in Chrome.
  /// @see https://github.com/w3c/csswg-drafts/issues/6383
  KRYS_NODISCARD FragmentClipReference FragmentClipReferenceOf(const layout::BoxFragment &fragment,
                                                               const LayoutRect &borderBox,
                                                               const layout::Box *inlineBox) noexcept;

  /// @brief Clips @p context to the clip path of @p box, whose reference boxes are @p reference's: a basic
  /// shape in one, the rounded rect of one, or an SVG `<clipPath>`.
  /// @return That `<clipPath>`, if it takes more than one path to clip to: CutToSVGClipPath() has to once
  /// what it clips is painted.
  /// @see https://drafts.csswg.org/css-masking-1/#the-clip-path
  KRYS_NODISCARD const layout::SVGFragment *ApplyFragmentClipPath(GraphicsContext &context,
                                                                  const layout::Box &box,
                                                                  const FragmentClipReference &reference,
                                                                  const FragmentPaintScope &scope,
                                                                  float deviceScaleFactor) noexcept;

  /// @brief What the `clip-path` of a box with @p style, whose reference boxes are @p reference's, clips it
  /// to, if that's a basic shape or a box.
  KRYS_NODISCARD Maybe<layout::SVGClipShape> FragmentClipShapeOf(const css::ComputedStyle &style,
                                                                 const FragmentClipReference &reference,
                                                                 float deviceScaleFactor) noexcept;

  /// @brief What the `filter` of a box is applied to, and what takes the space that's in to the box's.
  struct FragmentFilter
  {
    AffineTransform Transform;
    layout::FilteredBox Box;

    /// @brief What the box paints is in.
    RectF Bounds;
  };

  /// @brief What the `filter` of @p box, whose border box is @p borderBox, or its first piece's, is applied
  /// to, everything it paints being in @p bounds, from that box's top left: in its user space if any of it
  /// is a `<filter>`, whose lengths scale with its zoom, or else where it is.
  /// @see https://drafts.csswg.org/filter-effects-1/#filter-region
  KRYS_NODISCARD FragmentFilter FragmentFilterOf(const layout::Box &box, const LayoutRect &borderBox,
                                                 const LayoutRect &bounds, const FragmentPaintScope &scope,
                                                 float deviceScaleFactor) noexcept;

  /// @brief Whether the mask of a box with @p style and the border box @p borderBox, if it has one, has an
  /// effect on it: whether it's more than `<mask>`s that don't, of those in @p effects.
  KRYS_NODISCARD bool IsFragmentMasked(const css::ComputedStyle &style, const layout::SVGEffects *effects,
                                       const LayoutRect &borderBox) noexcept;

  /// @brief Masks what's been painted of @p positioned, whose border box is @p borderBox, by its mask
  /// layers and mask border, drawn into a layer of their own composited onto it with destination-in; an
  /// inline box's, piece by piece, and the blocks inside it as pieces of their own.
  void PaintFragmentMask(GraphicsContext &context, const PositionedFragment &positioned,
                         const LayoutRect &borderBox, const FragmentPaintScope &scope,
                         float deviceScaleFactor) noexcept;
}
