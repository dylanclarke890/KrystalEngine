#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Paint/CompositeOperator.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Images/ImagePaintingOptions.hpp"

namespace krys::web
{
  class GraphicsContext;
}

namespace krys::web::css::computed
{
  enum class MaskMode : uint8;
}

namespace krys::web::layout
{
  struct SVGClipShape;
  struct SVGFragment;
  struct SVGPlacedImage;
  class SVGRootFragment;
}

namespace krys::web::painting
{
  struct FragmentPaintScope;

  /// @brief Paints @p svg, the content of an outermost `<svg>` whose border and content boxes are @p
  /// borderBox and @p contentBox, clipped to the content box, its viewport, in the axes its overflow isn't
  /// visible in.
  /// @see https://svgwg.org/svg2-draft/render.html#PaintersModel
  void PaintSVG(GraphicsContext &context, const layout::SVGRootFragment &svg, const LayoutRect &borderBox,
                const LayoutRect &contentBox, const FragmentPaintScope &scope,
                float deviceScaleFactor) noexcept;

  /// @brief Paints @p fragment, and what's in it, in the user space it's in. It's only a hidden one if that's
  /// a marker, to paint on one of a shape's vertices.
  void PaintSVGFragment(GraphicsContext &context, const layout::SVGFragment &fragment,
                        const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

  /// @brief Paints what's in @p fragment, in its user space, but for what's only painted where it's referred
  /// to.
  void PaintSVGChildren(GraphicsContext &context, const layout::SVGFragment &fragment,
                        const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

  /// @brief Paints @p fragment's outline around @p rect.
  void PaintSVGOutline(GraphicsContext &context, const layout::SVGFragment &fragment, const RectF &rect,
                       float deviceScaleFactor) noexcept;

  /// @brief Whether @p fragment establishes a stacking context, which what's in it doesn't blend past.
  /// @see https://svgwg.org/svg2-draft/render.html#EstablishingStackingContex
  KRYS_NODISCARD bool IsSVGStackingContext(const layout::SVGFragment &fragment) noexcept;

  /// @brief Draws @p image, the part of it in @p visible.
  void PaintSVGPlacedImage(GraphicsContext &context, const layout::SVGPlacedImage &image,
                           const RectF &visible, ImagePaintingOptions options = {}) noexcept;

  /// @brief Whether something in @p fragment blends with what's under it, through all it's in as far as @p
  /// fragment: with what's under that too, unless it's painted as a group.
  /// @see https://drafts.csswg.org/compositing-1/#isolatedgroups
  KRYS_NODISCARD bool HasBlendedContent(const layout::SVGFragment &fragment) noexcept;

  /// @brief Clips @p context to @p shape, to nothing if that's empty.
  void ClipToSVGShape(GraphicsContext &context, const layout::SVGClipShape &shape) noexcept;

  /// @brief Fills the shape or text that @p fragment draws as a `<clipPath>` it's in clips to it, itself
  /// clipped, with @p context's fill.
  void FillSVGClippingShape(GraphicsContext &context, const layout::SVGFragment &fragment) noexcept;

  /// @brief Cuts what's been painted in the current transparency layer down to what the `<clipPath>` @p
  /// clipPath leaves of what has @p box as its object bounding box, whose user space @p context is in: for
  /// one that takes more than one path to clip to.
  /// @see https://drafts.csswg.org/css-masking-1/#ClipPathElement
  void CutToSVGClipPath(GraphicsContext &context, const layout::SVGFragment &clipPath,
                        const RectF &box) noexcept;

  /// @brief Paints the `<mask>` @p mask, for what has @p box as its object bounding box, whose user space @p
  /// context is in: its content's alpha or luminance, by @p mode, in black, composited with @p
  /// compositeOperator.
  /// @see https://drafts.csswg.org/css-masking-1/#svg-masks
  void PaintSVGMask(GraphicsContext &context, const layout::SVGFragment &mask, const RectF &box,
                    css::computed::MaskMode mode, CompositeOperator compositeOperator,
                    const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

  /// @brief Masks what's been painted of the SVG element that generated @p fragment in the current
  /// transparency layer, in its user space, by its mask layers.
  /// @see https://drafts.csswg.org/css-masking-1/#the-mask-image
  void PaintSVGMaskLayers(GraphicsContext &context, const layout::SVGFragment &fragment,
                          const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

  /// @brief A rectangle around everything PaintSVG() paints.
  KRYS_NODISCARD LayoutRect SVGPaintedBounds(const layout::SVGRootFragment &svg, const LayoutRect &borderBox,
                                             const LayoutRect &contentBox, const FragmentPaintScope &scope,
                                             float deviceScaleFactor) noexcept;

  /// @brief Paints the boxes in the `<foreignObject>` @p fragment, in its user space, as a stacking context.
  /// @see https://svgwg.org/svg2-draft/render.html#EstablishingStackingContex
  void PaintForeignContent(GraphicsContext &context, const layout::SVGFragment &fragment,
                           const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

  /// @brief A rectangle around everything PaintForeignContent() paints.
  KRYS_NODISCARD RectF ForeignContentInkBounds(const layout::SVGFragment &fragment,
                                               const FragmentPaintScope &scope,
                                               float deviceScaleFactor) noexcept;
}
