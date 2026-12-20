/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2003-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2010-2018 Google Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/CSS/Box/Computed/Margin.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MaximumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MinimumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Graphics/Images/ImageTypes.hpp"
#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"

namespace krys::web::inline_iterator
{
  class InlineBoxIterator;
}

namespace krys::web
{
  class GraphicsContext;
  class Image;
  class RenderBlock;
  class RenderBox;
  class RenderTextFragment;
  class StickyPositionViewportConstraints;
  class StyleImage;

  enum class LineDirection : bool
  {
    Horizontal,
    Vertical,
  };

  enum class ContentChangeType : uint8
  {
    Image,
    HDRImage,
    MaskImage,
    BackgroundImage,
    Canvas,
    CanvasPixels,
    Video,
    FullScreen,
    Model,
  };

  enum class BleedAvoidance : uint8
  {
    None,
    ShrinkBackground,
    UseTransparencyLayer,
    BackgroundOverBorder,
  };

  /// @brief A renderer that follows the CSS box model: a box or an inline box.
  class RenderBoxModelObject : public RenderLayerModelObject
  {
    KRYS_NON_COPY_MOVABLE(RenderBoxModelObject);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderBoxModelObject);

  public:
    ~RenderBoxModelObject() noexcept override;

    KRYS_NODISCARD bool HasVisibleBoxDecorationStyle() const noexcept;

    KRYS_NODISCARD bool RequiresLayer() const noexcept override;

    void SetSelectionState(HighlightState state) noexcept override;

    void ApplyTransform(TransformationMatrix &transform, const css::ComputedStyle &style,
                        const RectF &boundingBox,
                        EnumSet<css::TransformResolverOption> options) const noexcept override;

    using RenderLayerModelObject::ApplyTransform;

    KRYS_NODISCARD LayoutSize RelativePositionOffset() const noexcept;

    void ContentChanged(ContentChangeType changeType, const Maybe<RectF> &dirtyRect = null) noexcept;

    KRYS_NODISCARD bool HasAcceleratedCompositing() const noexcept;

    KRYS_NODISCARD bool HasRunningAcceleratedAnimations() const noexcept;

    /// @brief The rect a sticky box stays in: its scroller's scrolled clip rect, or the view's.
    KRYS_NODISCARD RectF ConstrainingRectForStickyPosition() const noexcept;

    /// @brief The box a sticky box scrolls with (its nearest overflow clip, or the view) and that box's
    /// layer, if it's a clip.
    KRYS_NODISCARD Pair<const RenderBox &, const RenderLayer *>
      EnclosingClippingBoxForStickyPosition() const noexcept;

    void ComputeStickyPositionConstraints(StickyPositionViewportConstraints &constraints,
                                          const RectF &constrainingRect) const noexcept;

    /// @brief How far a sticky box moves from where it's laid out to stay in view.
    KRYS_NODISCARD LayoutSize StickyPositionOffset() const noexcept;

    KRYS_NODISCARD LayoutSize OffsetForInFlowPosition() const noexcept;

    void MapAbsoluteToLocalPoint(EnumSet<MapCoordinatesMode> mode,
                                 TransformState &transformState) const noexcept override;

    KRYS_NODISCARD virtual LayoutUnit OffsetLeft() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit OffsetTop() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit OffsetWidth() const noexcept = 0;

    KRYS_NODISCARD virtual LayoutUnit OffsetHeight() const noexcept = 0;

    KRYS_NODISCARD virtual LayoutRect BorderBoundingBox() const noexcept = 0;

    /// @brief The rect sticky positioning moves, relative to the container.
    KRYS_NODISCARD virtual LayoutRect FrameRectForStickyPositioning() const noexcept = 0;

    // Used to resolve the CSS padding values, which can be percentages of the containing block's width.
    KRYS_NODISCARD LayoutUnit ComputedCSSPaddingTop() const noexcept;

    KRYS_NODISCARD LayoutUnit ComputedCSSPaddingBottom() const noexcept;

    KRYS_NODISCARD LayoutUnit ComputedCSSPaddingLeft() const noexcept;

    KRYS_NODISCARD LayoutUnit ComputedCSSPaddingRight() const noexcept;

    KRYS_NODISCARD LayoutUnit ComputedCSSPaddingBefore() const noexcept;

    KRYS_NODISCARD LayoutUnit ComputedCSSPaddingAfter() const noexcept;

    KRYS_NODISCARD LayoutUnit ComputedCSSPaddingStart() const noexcept;

    KRYS_NODISCARD LayoutUnit ComputedCSSPaddingEnd() const noexcept;

    KRYS_NODISCARD virtual RectEdges<LayoutUnit> Padding() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit PaddingTop() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit PaddingBottom() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit PaddingLeft() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit PaddingRight() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit PaddingBefore() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit PaddingAfter() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit PaddingStart() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit PaddingEnd() const noexcept;

    KRYS_NODISCARD virtual RectEdges<LayoutUnit> BorderWidths() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit BorderTop() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit BorderBottom() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit BorderLeft() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit BorderRight() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit HorizontalBorderExtent() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit VerticalBorderExtent() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit BorderBefore() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit BorderAfter() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit BorderStart() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit BorderEnd() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderAndPaddingStart() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderAndPaddingEnd() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderAndPaddingBefore() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderAndPaddingAfter() const noexcept;

    KRYS_NODISCARD LayoutUnit MarginAndBorderAndPaddingStart() const noexcept;

    KRYS_NODISCARD LayoutUnit MarginAndBorderAndPaddingEnd() const noexcept;

    KRYS_NODISCARD LayoutUnit MarginAndBorderAndPaddingBefore() const noexcept;

    KRYS_NODISCARD LayoutUnit MarginAndBorderAndPaddingAfter() const noexcept;

    KRYS_NODISCARD LayoutUnit VerticalBorderAndPaddingExtent() const noexcept;

    KRYS_NODISCARD LayoutUnit HorizontalBorderAndPaddingExtent() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderAndPaddingLogicalHeight() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderAndPaddingLogicalWidth() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderAndPaddingLogicalLeft() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderAndPaddingLogicalRight() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderLogicalLeft() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderLogicalRight() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderLogicalWidth() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderLogicalHeight() const noexcept;

    KRYS_NODISCARD LayoutUnit PaddingLogicalLeft() const noexcept;

    KRYS_NODISCARD LayoutUnit PaddingLogicalRight() const noexcept;

    KRYS_NODISCARD LayoutUnit PaddingLogicalWidth() const noexcept;

    KRYS_NODISCARD LayoutUnit PaddingLogicalHeight() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit MarginTop() const noexcept = 0;

    KRYS_NODISCARD virtual LayoutUnit MarginBottom() const noexcept = 0;

    KRYS_NODISCARD virtual LayoutUnit MarginLeft() const noexcept = 0;

    KRYS_NODISCARD virtual LayoutUnit MarginRight() const noexcept = 0;

    KRYS_NODISCARD virtual LayoutUnit MarginBefore(WritingMode writingMode) const noexcept = 0;

    KRYS_NODISCARD virtual LayoutUnit MarginAfter(WritingMode writingMode) const noexcept = 0;

    KRYS_NODISCARD virtual LayoutUnit MarginStart(WritingMode writingMode) const noexcept = 0;

    KRYS_NODISCARD virtual LayoutUnit MarginEnd(WritingMode writingMode) const noexcept = 0;

    KRYS_NODISCARD LayoutUnit MarginBefore() const noexcept;

    KRYS_NODISCARD LayoutUnit MarginAfter() const noexcept;

    KRYS_NODISCARD LayoutUnit MarginStart() const noexcept;

    KRYS_NODISCARD LayoutUnit MarginEnd() const noexcept;

    KRYS_NODISCARD LayoutUnit VerticalMarginExtent() const noexcept;

    KRYS_NODISCARD LayoutUnit HorizontalMarginExtent() const noexcept;

    KRYS_NODISCARD LayoutUnit MarginLogicalHeight() const noexcept;

    KRYS_NODISCARD LayoutUnit MarginLogicalWidth() const noexcept;

    KRYS_NODISCARD bool HasInlineDirectionBordersPaddingOrMargin() const noexcept;

    KRYS_NODISCARD bool HasInlineDirectionBordersOrPadding() const noexcept;

    KRYS_NODISCARD virtual LayoutUnit ContainingBlockLogicalWidthForContent() const noexcept;

    KRYS_NODISCARD RenderBlock *
      ContainingBlockForAutoHeightDetection(const css::computed::PreferredSize &logicalHeight) const noexcept;

    KRYS_NODISCARD RenderBlock *
      ContainingBlockForAutoHeightDetection(const css::computed::MinimumSize &logicalHeight) const noexcept;

    KRYS_NODISCARD RenderBlock *
      ContainingBlockForAutoHeightDetection(const css::computed::MaximumSize &logicalHeight) const noexcept;

    /// @brief For a `::first-letter` renderer, the text after the first letter.
    KRYS_NODISCARD RenderTextFragment *FirstLetterRemainingText() const noexcept;

    void SetFirstLetterRemainingText(RenderTextFragment &remainingText) noexcept;

    void ClearFirstLetterRemainingText() noexcept;

  public:
    enum class ScaleByUsedZoom : bool
    {
      No,
      Yes,
    };

    /// @brief The size @p image is drawn at in a positioning area of @p positioningAreaSize, from its natural
    /// size and ratio where it has them.
    KRYS_NODISCARD LayoutSize CalculateImageIntrinsicDimensions(StyleImage *image,
                                                                const LayoutSize &positioningAreaSize,
                                                                ScaleByUsedZoom) const noexcept;

    /// @brief The size @p image is drawn at in a positioning area of @p positioningAreaSize for @p renderer,
    /// if there's one, from its natural size and ratio where it has them, scaled by @p usedZoom.
    KRYS_NODISCARD static LayoutSize CalculateImageIntrinsicDimensions(StyleImage &image,
                                                                       const LayoutSize &positioningAreaSize,
                                                                       const RenderElement *renderer,
                                                                       float usedZoom) noexcept;

    /// @brief Whether the root's fixed background is painted in its layer's coordinates: never, as there's no
    /// compositing.
    KRYS_NODISCARD static bool FixedBackgroundPaintsInLocalCoordinates() noexcept;

    /// @brief Whether @p image is decoded for drawing synchronously, or on the work queue, drawing nothing
    /// until it's decoded.
    KRYS_NODISCARD DecodingMode DecodingModeForImageDraw(const Image &image,
                                                         const PaintInfo &paintInfo) const noexcept;

    /// @brief How @p image is interpolated when drawn at @p size.
    /// @brief Paints the box's text in black into @p context, as the mask of `background-clip: text`: the
    /// text of @p inlineBox if it's an inline box's, otherwise all the box's text.
    void PaintMaskForTextFillBox(GraphicsContext &context, const RectF &paintRect,
                                 const inline_iterator::InlineBoxIterator &inlineBox,
                                 const LayoutRect &scrolledPaintRect) noexcept;

    KRYS_NODISCARD InterpolationQuality ChooseInterpolationQuality(GraphicsContext &, Image &image,
                                                                   const void *layer,
                                                                   const LayoutSize &size) const noexcept;

    /// @brief Whether every side of the border is opaque and at least two device pixels wide (at
    /// @p contextScale), so the background's edge needn't show beneath it.
    KRYS_NODISCARD bool BorderObscuresBackgroundEdge(const SizeF &contextScale) const noexcept;

    /// @brief Whether every side of the border is opaque and solid, so the background needn't show beneath
    /// it.
    KRYS_NODISCARD bool BorderObscuresBackground() const noexcept;

    /// @brief The shape of the content box, inset from the border box by the borders and the padding.
    KRYS_NODISCARD BorderShape BorderShapeForContentClipping(const LayoutRect &borderBoxRect,
                                                             RectEdges<bool> closedEdges = {
                                                               true}) const noexcept;

  protected:
    void RemoveOutOfFlowBoxesIfNeededOnStyleChange(RenderBlock &delegateBlock,
                                                   const css::ComputedStyle &oldStyle,
                                                   const css::ComputedStyle &newStyle) noexcept;

    RenderBoxModelObject(Type type, Element &element, css::ComputedStyle &&style,
                         EnumSet<TypeFlag> baseTypeFlags, TypeSpecificFlags typeSpecificFlags) noexcept;

    RenderBoxModelObject(Type type, Document &document, css::ComputedStyle &&style,
                         EnumSet<TypeFlag> baseTypeFlags, TypeSpecificFlags typeSpecificFlags) noexcept;

    void WillBeDestroyed() noexcept override;

    void StyleWillChange(css::StyleDifference diff, const css::ComputedStyle &newStyle) noexcept override;

    void UpdateFromStyle() noexcept override;

    KRYS_NODISCARD LayoutPoint
      AdjustedPositionRelativeToOffsetParent(const LayoutPoint &startPoint) const noexcept;

    KRYS_NODISCARD LayoutUnit
      ResolveLengthPercentageUsingContainerLogicalWidth(const auto &value) const noexcept
    {
      LayoutUnit containerWidth;
      if (value.IsPercentOrCalculated())
      {
        containerWidth = ContainingBlockLogicalWidthForContent();
      }
      return css::ToUsedKeywordsAsZero<LayoutUnit>(value, containerWidth, Style().UsedZoomForLength());
    }

    KRYS_NODISCARD LayoutUnit ResolveLengthPercentageUsingContainerLogicalWidth(
      const auto &value, const css::ZoomFactor &zoomFactor) const noexcept
    {
      LayoutUnit containerWidth;
      if (value.IsPercentOrCalculated())
      {
        containerWidth = ContainingBlockLogicalWidthForContent();
      }
      return css::ToUsedKeywordsAsZero<LayoutUnit>(value, containerWidth, zoomFactor);
    }

  private:
    KRYS_NODISCARD RenderBlock *
      ContainingBlockForAutoHeightDetectionGeneric(const auto &logicalHeight) const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderBoxModelObject)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderBoxModelObject();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
