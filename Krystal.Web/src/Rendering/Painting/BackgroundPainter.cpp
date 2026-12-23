/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2005 Allan Sandfeld Jensen (kde@carewolf.com)
 *           (C) 2005, 2006 Samuel Weinig (sam.weinig@gmail.com)
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2010-2013 Google Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/Painting/BackgroundPainter.hpp"
#include "Krystal.Colour/ColourBlending.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/RepeatStyle.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Painting/BorderPainter.hpp"
#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCell.hpp"
#include <cmath>
#include <ranges>

namespace krys::web
{
  BackgroundImageGeometry::BackgroundImageGeometry(const LayoutRect &destinationRect,
                                                   const LayoutSize &tileSizeWithoutPixelSnapping,
                                                   const LayoutSize &tileSize, const LayoutSize &phase,
                                                   const LayoutSize &spaceSize, bool fixedAttachment) noexcept
      : DestinationRect(destinationRect), DestinationOrigin(destinationRect.Location()),
        TileSizeWithoutPixelSnapping(tileSizeWithoutPixelSnapping), TileSize(tileSize), Phase(phase),
        SpaceSize(spaceSize), HasNonLocalGeometry(fixedAttachment)
  {
  }

  BackgroundPainter::BackgroundPainter(RenderBoxModelObject &renderer, const PaintInfo &paintInfo) noexcept
      : _renderer(renderer), _paintInfo(paintInfo)
  {
    // background-clip has no effect when painting the root background.
    // https://www.w3.org/TR/css-backgrounds-3/#background-clip
    if (_renderer.IsDocumentElementRenderer())
    {
      SetOverrideClip(css::computed::FillBox::BorderBox);
    }
  }

  void BackgroundPainter::PaintBackground(const LayoutRect &paintRect,
                                          BleedAvoidance bleedAvoidance) const noexcept
  {
    if (_renderer.IsDocumentElementRenderer())
    {
      PaintRootBoxFillLayers();
      return;
    }

    if (!PaintsOwnBackground(_renderer))
    {
      return;
    }

    if (auto *renderBox = DynamicDowncast<RenderBox>(_renderer))
    {
      if (renderBox->BackgroundIsKnownToBeObscured(paintRect.Location())
          && !BoxShadowShouldBeAppliedToBackground(*renderBox, paintRect.Location(), bleedAvoidance, {}))
      {
        return;
      }
    }

    auto backgroundColor = _renderer.Style().ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
    auto compositeOp = Document().CompositeOperatorForBackgroundColor(backgroundColor, _renderer);

    PaintFillLayers(backgroundColor, _renderer.Style().BackgroundLayers(), paintRect, bleedAvoidance,
                    compositeOp);
  }

  void BackgroundPainter::PaintRootBoxFillLayers() const noexcept
  {
    krys_debug_assert(_renderer.IsDocumentElementRenderer());
    if (_paintInfo.SkipRootBackground())
    {
      return;
    }

    auto *rootBackgroundRenderer = View().RendererForRootBackground();
    if (!rootBackgroundRenderer)
    {
      return;
    }

    const auto &style = rootBackgroundRenderer->Style();
    auto backgroundColor = style.ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
    auto compositeOp = Document().CompositeOperatorForBackgroundColor(backgroundColor, _renderer);

    PaintFillLayers(backgroundColor, style.BackgroundLayers(), View().BackgroundRect(), BleedAvoidance::None,
                    compositeOp, rootBackgroundRenderer);
  }

  bool BackgroundPainter::PaintsOwnBackground(const RenderBoxModelObject &renderer) noexcept
  {
    if (!renderer.IsBody())
    {
      return true;
    }

    if (renderer.ShouldApplyAnyContainment())
    {
      return true;
    }

    // The <body> only paints its background if the root element has defined a background independent of the
    // body, or if the <body>'s parent is not the document element's renderer (e.g. inside SVG foreignObject).
    auto *documentElementRenderer = renderer.GetDocument().DocumentElement()->Renderer();
    return !documentElementRenderer || documentElementRenderer->ShouldApplyAnyContainment()
           || documentElementRenderer->HasBackground() || documentElementRenderer != renderer.Parent();
  }

  void BackgroundPainter::PaintFillLayers(const Colour &color,
                                          const css::computed::BackgroundLayers &fillLayerList,
                                          const LayoutRect &rect, BleedAvoidance bleedAvoidance,
                                          CompositeOperator op,
                                          RenderElement *backgroundObject) const noexcept
  {
    PaintFillLayersImpl(color, fillLayerList, rect, bleedAvoidance, op, backgroundObject);
  }

  void BackgroundPainter::PaintFillLayers(const Colour &color, const css::computed::MaskLayers &fillLayerList,
                                          const LayoutRect &rect, BleedAvoidance bleedAvoidance,
                                          CompositeOperator op,
                                          RenderElement *backgroundObject) const noexcept
  {
    PaintFillLayersImpl(color, fillLayerList, rect, bleedAvoidance, op, backgroundObject);
  }

  template <typename TLayers>
  void BackgroundPainter::PaintFillLayersImpl(const Colour &color, const TLayers &fillLayers,
                                              const LayoutRect &rect, BleedAvoidance bleedAvoidance,
                                              CompositeOperator op,
                                              RenderElement *backgroundObject) const noexcept
  {
    using TLayer = typename TLayers::value_type;
    // Blended layers are drawn into a buffer of their own, so they blend with each other and not with what's
    // under the element.
    // FIXME: Skipping the layers an opaque layer hides.
    bool shouldDrawBackgroundInSeparateBuffer =
      std::ranges::any_of(fillLayers.UsedValues(), [](const TLayer &layer)
                          { return layer.GetBlendMode() != css::computed::MixBlendMode::Normal; });

    auto &context = _paintInfo.Context();
    auto baseBgColorUsage = BaseBackgroundColorUse;

    if (shouldDrawBackgroundInSeparateBuffer)
    {
      PaintFillLayerImpl(color, FillLayerToPaint<TLayer> {.Layer = fillLayers.UsedLast(), .IsLast = true},
                         rect, bleedAvoidance, {}, {}, op, backgroundObject, BaseBackgroundColorOnly);
      baseBgColorUsage = BaseBackgroundColorSkip;
      context.BeginTransparencyLayer(1);
    }

    for (const auto &layer : fillLayers.UsedValues() | std::views::reverse)
    {
      PaintFillLayerImpl(
        color, FillLayerToPaint<TLayer> {.Layer = layer, .IsLast = &layer == &fillLayers.UsedLast()}, rect,
        bleedAvoidance, {}, {}, op, backgroundObject, baseBgColorUsage);
    }

    if (shouldDrawBackgroundInSeparateBuffer)
    {
      context.EndTransparencyLayer();
    }
  }

  namespace
  {
    /// @brief The operator a mask layer is drawn onto the layers below it with.
    /// @see https://drafts.csswg.org/css-masking-1/#the-mask-composite
    KRYS_NODISCARD CompositeOperator MaskCompositeOperator(css::computed::MaskComposite composite,
                                                           bool isBottomLayer) noexcept
    {
      // There's nothing below the bottom layer to combine with, so its operator is ignored.
      if (isBottomLayer)
      {
        return CompositeOperator::SourceOver;
      }
      switch (composite)
      {
        case css::computed::MaskComposite::Add:       return CompositeOperator::SourceOver;
        case css::computed::MaskComposite::Subtract:  return CompositeOperator::SourceOut;
        case css::computed::MaskComposite::Intersect: return CompositeOperator::SourceIn;
        case css::computed::MaskComposite::Exclude:   return CompositeOperator::Xor;
      }
      krys_unreachable();
    }

    void ApplyBoxShadowForBackground(GraphicsContext &context, const css::ComputedStyle &style) noexcept
    {
      for (const auto &shadow : style.BoxShadow())
      {
        if (css::computed::IsInset(shadow))
        {
          continue;
        }

        const auto &zoomFactor = style.UsedZoomForLength();
        SizeF shadowOffset(shadow.Location->x().ResolveZoom(zoomFactor),
                           shadow.Location->y().ResolveZoom(zoomFactor));
        const float blur = shadow.Blur.ResolveZoom(zoomFactor);
        context.SetDropShadow(
          {.Offset = shadowOffset,
           .BlurRadius = {blur, blur},
           .Colour = style.ColorResolvingCurrentColor(shadow.Color).ToColourTypeLossy<SRGBA<uint8>>()});
        break;
      }
    }
  }

  void BackgroundPainter::PaintFillLayer(const Colour &color,
                                         const FillLayerToPaint<css::computed::BackgroundLayer> &layer,
                                         const LayoutRect &rect, BleedAvoidance bleedAvoidance,
                                         const inline_iterator::InlineBoxIterator &inlineBoxIterator,
                                         const LayoutRect &backgroundImageStrip, CompositeOperator op,
                                         RenderElement *backgroundObject,
                                         BaseBackgroundColorUsage baseBgColorUsage) const noexcept
  {
    PaintFillLayerImpl(color, layer, rect, bleedAvoidance, inlineBoxIterator, backgroundImageStrip, op,
                       backgroundObject, baseBgColorUsage);
  }

  void BackgroundPainter::PaintFillLayer(const Colour &color,
                                         const FillLayerToPaint<css::computed::MaskLayer> &layer,
                                         const LayoutRect &rect, BleedAvoidance bleedAvoidance,
                                         const inline_iterator::InlineBoxIterator &inlineBoxIterator,
                                         const LayoutRect &backgroundImageStrip, CompositeOperator op,
                                         RenderElement *backgroundObject,
                                         BaseBackgroundColorUsage baseBgColorUsage) const noexcept
  {
    PaintFillLayerImpl(color, layer, rect, bleedAvoidance, inlineBoxIterator, backgroundImageStrip, op,
                       backgroundObject, baseBgColorUsage);
  }

  template <typename TLayer>
  void BackgroundPainter::PaintFillLayerImpl(const Colour &color, const FillLayerToPaint<TLayer> &layer,
                                             const LayoutRect &rect, BleedAvoidance bleedAvoidance,
                                             const inline_iterator::InlineBoxIterator &inlineBoxIterator,
                                             const LayoutRect &backgroundImageStrip, CompositeOperator op,
                                             RenderElement *backgroundObject,
                                             BaseBackgroundColorUsage baseBgColorUsage) const noexcept
  {
    GraphicsContext &context = _paintInfo.Context();

    if ((context.PaintingDisabled() && !context.DetectingContentfulPaint()) || rect.IsEmpty())
    {
      return;
    }

    auto closedEdges = inlineBoxIterator ? inlineBoxIterator->ClosedEdges() : RectEdges<bool> {true};

    const auto &style = _renderer.Style();
    auto layerClip = css::computed::ToVisualBox(_overrideClip.value_or(layer.Layer.GetClip()));

    bool hasRoundedBorder =
      css::computed::HasBorderRadius(style)
      && (closedEdges.Start(style.GetWritingMode()) || closedEdges.End(style.GetWritingMode()));
    bool clippedWithLocalScrolling =
      _renderer.HasNonVisibleOverflow()
      && layer.Layer.GetAttachment() == css::computed::FillAttachment::LocalBackground;
    bool isBorderFill = layerClip == css::computed::FillBox::BorderBox;
    bool isRoot = _renderer.IsDocumentElementRenderer();

    Colour bgColor = color;
    auto bgImage = layer.Layer.GetImage().TryStyleImage();
    bool shouldPaintBackgroundImage = bgImage && bgImage->CanRender(&_renderer, style.UsedZoom());

    // FIXME: Contentful paint detection, and invalidating images with asynchronous decodes for a host's
    // snapshot (detectingContentfulPaint, invalidatingImagesWithAsyncDecodes).

    bool baseBgColorOnly = (baseBgColorUsage == BaseBackgroundColorOnly);
    if (baseBgColorOnly && (!isRoot || !layer.IsLast || bgColor.IsOpaque()))
    {
      return;
    }

    bool colorVisible = bgColor.IsVisible();
    float deviceScaleFactor = Document().DeviceScaleFactor();
    RectF pixelSnappedRect = SnapRectToDevicePixels(rect, deviceScaleFactor);

    auto borderShapeRespectingBleedAvoidance =
      [&](RectEdges<bool> closedEdges, bool shrinkForBleedAvoidance = true)
    {
      auto borderRect = rect;
      if (shrinkForBleedAvoidance && bleedAvoidance == BleedAvoidance::ShrinkBackground)
      {
        // Ideally we'd use the border rect, but add a device pixel of additional inset to preserve corner
        // shape.
        borderRect = ShrinkRectByOneDevicePixel(_paintInfo.Context(), borderRect, deviceScaleFactor);
      }

      return BorderShape::ShapeForBorderRect(style, borderRect, closedEdges);
    };

    // Fast path for drawing simple color backgrounds.
    if (!isRoot && !clippedWithLocalScrolling && !shouldPaintBackgroundImage && isBorderFill && layer.IsLast)
    {
      if (!colorVisible)
      {
        return;
      }

      bool applyBoxShadowToBackground =
        BoxShadowShouldBeAppliedToBackground(_renderer, rect.Location(), bleedAvoidance, inlineBoxIterator);
      GraphicsContextStateSaver shadowStateSaver(context, applyBoxShadowToBackground);
      if (applyBoxShadowToBackground)
      {
        ApplyBoxShadowForBackground(context, style);
      }

      if (hasRoundedBorder && bleedAvoidance != BleedAvoidance::UseTransparencyLayer)
      {
        auto borderShape = borderShapeRespectingBleedAvoidance(closedEdges);
        auto previousOperator = context.CompositeOperation();
        bool saveRestoreCompositeOp = op != previousOperator;
        if (saveRestoreCompositeOp)
        {
          context.SetCompositeOperation(op);
        }

        if (bleedAvoidance == BleedAvoidance::BackgroundOverBorder)
        {
          borderShape.FillInnerShape(context, bgColor, deviceScaleFactor);
        }
        else
        {
          borderShape.FillOuterShape(context, bgColor, deviceScaleFactor);
        }

        if (saveRestoreCompositeOp)
        {
          context.SetCompositeOperation(previousOperator);
        }
      }
      else
      {
        context.FillRect(pixelSnappedRect, bgColor, op);
      }

      return;
    }

    auto clipForBorder = [&]() -> Maybe<css::computed::FillBox>
    {
      if (!hasRoundedBorder)
      {
        return {};
      }

      // FillBox::BorderBox radius clipping is taken care of by BleedAvoidance::UseTransparencyLayer
      if (layerClip == css::computed::FillBox::BorderBox
          && bleedAvoidance == BleedAvoidance::UseTransparencyLayer)
      {
        return {};
      }

      if (bleedAvoidance == BleedAvoidance::BackgroundOverBorder)
      {
        return css::computed::FillBox::PaddingBox;
      }

      return layerClip;
    }();

    GraphicsContextStateSaver clipToBorderStateSaver(context, clipForBorder.has_value());
    if (clipForBorder)
    {
      switch (*clipForBorder)
      {
        case css::computed::FillBox::BorderBox:
        case css::computed::FillBox::BorderArea:
        case css::computed::FillBox::Text:
        case css::computed::FillBox::BorderAreaText:
        case css::computed::FillBox::NoClip:
        {
          auto borderShape = borderShapeRespectingBleedAvoidance(closedEdges, isBorderFill);
          borderShape.ClipToOuterShape(context, deviceScaleFactor);
          break;
        }
        case css::computed::FillBox::PaddingBox:
        {
          auto borderShape = borderShapeRespectingBleedAvoidance(closedEdges, isBorderFill);
          borderShape.ClipToInnerShape(context, deviceScaleFactor);
          break;
        }
        case css::computed::FillBox::ContentBox:
        {
          auto borderShape = _renderer.BorderShapeForContentClipping(rect);
          borderShape.ClipToInnerShape(context, deviceScaleFactor);
          break;
        }
      }
    }

    LayoutUnit bLeft = closedEdges.Left() ? _renderer.BorderLeft() : 0_lu;
    LayoutUnit bRight = closedEdges.Right() ? _renderer.BorderRight() : 0_lu;
    LayoutUnit pLeft = closedEdges.Left() ? _renderer.PaddingLeft() : 0_lu;
    LayoutUnit pRight = closedEdges.Right() ? _renderer.PaddingRight() : 0_lu;

    GraphicsContextStateSaver clipWithScrollingStateSaver(context, clippedWithLocalScrolling);
    LayoutRect scrolledPaintRect = rect;
    if (clippedWithLocalScrolling)
    {
      // Clip to the overflow area.
      auto &renderBox = Downcast<RenderBox>(_renderer);
      context.Clip(RectF(renderBox.OverflowClipRect(rect.Location())));

      // Adjust the paint rect to reflect a scrolled content box with borders at the ends.
      scrolledPaintRect.MoveBy(-renderBox.GetScrollPosition());
      scrolledPaintRect.SetWidth(bLeft + renderBox.Layer()->ScrollWidth() + bRight);
      scrolledPaintRect.SetHeight(renderBox.BorderTop() + renderBox.Layer()->ScrollHeight()
                                  + renderBox.BorderBottom());
    }

    GraphicsContextStateSaver backgroundClipStateSaver(context, false);

    TransparencyLayerScope backgroundClipOuterLayerScope(context, 1, false);
    TransparencyLayerScope backgroundClipInnerLayerScope(context, 1, false);

    // Clips the background to what `paintFunction` draws: it's drawn into a layer, and the background is
    // drawn into a second one composited onto it with source-in.
    auto setupMaskingBackgroundClip =
      [&](const LayoutRect &borderRect,
          const Func<void(GraphicsContext &, const LayoutRect &, const RectF &)> &paintFunction)
    {
      auto transparencyLayerBounds = SnapRectToDevicePixels(rect, deviceScaleFactor);
      transparencyLayerBounds.Intersect(SnapRectToDevicePixels(_paintInfo.Rect, deviceScaleFactor));
      transparencyLayerBounds.Inflate(1);

      backgroundClipStateSaver.Save();
      context.Clip(transparencyLayerBounds);
      backgroundClipOuterLayerScope.BeginLayer(1);

      paintFunction(context, borderRect, transparencyLayerBounds);
      context.SetCompositeOperation(CompositeOperator::SourceIn);

      backgroundClipInnerLayerScope.BeginLayer(1);
      context.SetCompositeOperation(CompositeOperator::SourceOver);
    };

    switch (layerClip)
    {
      case css::computed::FillBox::BorderBox: break;
      case css::computed::FillBox::PaddingBox:
      case css::computed::FillBox::ContentBox:
      {
        // Clip to the padding or content boxes as necessary.
        if (!clipForBorder)
        {
          bool includePadding = layerClip == css::computed::FillBox::ContentBox;
          LayoutRect clipRect = LayoutRect(
            scrolledPaintRect.X() + bLeft + (includePadding ? pLeft : 0_lu),
            scrolledPaintRect.Y() + _renderer.BorderTop() + (includePadding ? _renderer.PaddingTop() : 0_lu),
            scrolledPaintRect.Width() - bLeft - bRight - (includePadding ? pLeft + pRight : 0_lu),
            scrolledPaintRect.Height() - _renderer.BorderTop() - _renderer.BorderBottom()
              - (includePadding ? _renderer.PaddingTop() + _renderer.PaddingBottom() : 0_lu));
          backgroundClipStateSaver.Save();
          context.Clip(RectF(clipRect));
        }
        break;
      }
      case css::computed::FillBox::Text:
      {
        // The text is drawn into a mask that clips the background, no bigger than the dirty part of the
        // background.
        setupMaskingBackgroundClip(
          rect,
          [&](GraphicsContext &maskContext, const LayoutRect &, const RectF &paintRect)
          {
            _renderer.PaintMaskForTextFillBox(maskContext, paintRect, inlineBoxIterator, scrolledPaintRect);
          });
        break;
      }
      case css::computed::FillBox::BorderArea:
      {
        if (auto borderAreaPath =
              BorderPainter::PathForBorderArea(rect, style, deviceScaleFactor, closedEdges))
        {
          backgroundClipStateSaver.Save();
          context.ClipPath(*borderAreaPath);
          break;
        }

        // Borders that can't be made into a path (dotted, dashed and the like) are drawn into a mask.
        setupMaskingBackgroundClip(
          rect,
          [&](GraphicsContext &maskContext, const LayoutRect &borderRect, const RectF &paintRect)
          {
            PaintInfo borderPaintInfo(maskContext, LayoutRect(paintRect), PaintPhase::BlockBackground,
                                      {PaintBehavior::ForceBlackBorder});
            BorderPainter(_renderer, borderPaintInfo).PaintBorder(borderRect, style);
          });
        break;
      }
      case css::computed::FillBox::BorderAreaText:
      {
        // The border and the text are drawn into one mask, which clips the background to their union.
        setupMaskingBackgroundClip(
          rect,
          [&](GraphicsContext &maskContext, const LayoutRect &borderRect, const RectF &paintRect)
          {
            PaintInfo borderPaintInfo(maskContext, LayoutRect(paintRect), PaintPhase::BlockBackground,
                                      {PaintBehavior::ForceBlackBorder});
            BorderPainter(_renderer, borderPaintInfo).PaintBorder(borderRect, style);
            _renderer.PaintMaskForTextFillBox(maskContext, paintRect, inlineBoxIterator, scrolledPaintRect);
          });
        break;
      }
      case css::computed::FillBox::NoClip: break;
    }

    auto isOpaqueRoot = false;
    if (isRoot)
    {
      bool shouldPaintBaseBackground = View().RootElementShouldPaintBaseBackground();
      isOpaqueRoot = !layer.IsLast || bgColor.IsOpaque() || shouldPaintBaseBackground;
      if (!shouldPaintBaseBackground)
      {
        baseBgColorUsage = BaseBackgroundColorSkip;
      }
    }

    // Paint the color first underneath all images, culled if background image occludes it.
    // FIXME: In the bgLayer.hasFiniteBounds() case, we could improve the culling test
    // by verifying whether the background image covers the entire layout rect.
    if (layer.IsLast)
    {
      LayoutRect backgroundRect(scrolledPaintRect);
      bool applyBoxShadowToBackground =
        BoxShadowShouldBeAppliedToBackground(_renderer, rect.Location(), bleedAvoidance, inlineBoxIterator);
      if (applyBoxShadowToBackground || !shouldPaintBackgroundImage || !layer.Layer.HasOpaqueImage(_renderer)
          || !layer.Layer.HasRepeatXY() || layer.Layer.GetSize().IsEmpty())
      {
        if (!applyBoxShadowToBackground)
        {
          backgroundRect.Intersect(_paintInfo.Rect);
        }

        // If we have an alpha and we are painting the root element, blend with the base background color.
        Colour baseColor;
        bool shouldClearBackground = false;
        if ((baseBgColorUsage != BaseBackgroundColorSkip) && isOpaqueRoot)
        {
          baseColor = View().FrameView().BaseBackgroundColor();
          if (!baseColor.IsVisible())
          {
            shouldClearBackground = true;
          }
        }

        GraphicsContextStateSaver shadowStateSaver(context, applyBoxShadowToBackground);
        if (applyBoxShadowToBackground)
        {
          ApplyBoxShadowForBackground(context, style);
        }

        RectF backgroundRectForPainting = SnapRectToDevicePixels(backgroundRect, deviceScaleFactor);
        if (baseColor.IsVisible())
        {
          if (!baseBgColorOnly && bgColor.IsVisible())
          {
            baseColor = BlendSourceOver(baseColor, bgColor);
          }
          context.FillRect(backgroundRectForPainting, baseColor, CompositeOperator::Copy);
        }
        else if (!baseBgColorOnly && bgColor.IsVisible())
        {
          auto operation = context.CompositeOperation();
          if (shouldClearBackground)
          {
            if (op == CompositeOperator::DestinationOut) // We're punching out the background.
            {
              operation = op;
            }
            else
            {
              operation = CompositeOperator::Copy;
            }
          }
          context.FillRect(backgroundRectForPainting, bgColor, operation);
        }
        else if (shouldClearBackground)
        {
          context.ClearRect(backgroundRectForPainting);
        }
      }
    }

    // no progressive loading of the background image
    if (!baseBgColorOnly && shouldPaintBackgroundImage)
    {
      // Multiline inline boxes paint like the image was one long strip spanning lines. The
      // backgroundImageStrip is this fictional rectangle.
      auto imageRect = backgroundImageStrip.IsEmpty() ? scrolledPaintRect : backgroundImageStrip;
      auto paintOffset = backgroundImageStrip.IsEmpty() ? rect.Location() : backgroundImageStrip.Location();
      auto geometry = CalculateFillLayerImageGeometryImpl(_renderer, _paintInfo.PaintContainer, layer.Layer,
                                                          paintOffset, imageRect, _overrideOrigin);

      auto &clientForBackgroundImage =
        backgroundObject ? *backgroundObject : static_cast<RenderElement &>(_renderer);
      bgImage->SetContainerContextForRenderer(
        clientForBackgroundImage, SizeF(geometry.TileSizeWithoutPixelSnapping), _renderer.Style().UsedZoom());

      geometry.Clip(LayoutRect(pixelSnappedRect));
      RefPtr<Image> image;
      bool isFirstLine = inlineBoxIterator && inlineBoxIterator->GetLineBox()->IsFirst();
      if (!geometry.DestinationRect.IsEmpty()
          && (image = bgImage->GetImage(backgroundObject ? backgroundObject : &_renderer,
                                        SizeF(geometry.TileSize), context, isFirstLine)))
      {
        // Set for every layer, so a mask's doesn't outlast it.
        bool isLuminanceMask = false;
        auto layerOp = op;
        if constexpr (SameType<TLayer, css::computed::MaskLayer>)
        {
          isLuminanceMask = layer.Layer.GetMaskMode() == css::computed::MaskMode::Luminance;
          if (op == CompositeOperator::SourceOver)
          {
            layerOp = MaskCompositeOperator(layer.Layer.GetComposite(), layer.IsLast);
          }
        }
        context.SetDrawLuminanceMask(isLuminanceMask);

        ImagePaintingOptions options = {
          layerOp, css::ConvertToPlatform(layer.Layer.GetBlendMode()),
          _renderer.DecodingModeForImageDraw(*image, _paintInfo),
          (backgroundObject ? *backgroundObject : _renderer).GetImageOrientation(),
          _renderer.ChooseInterpolationQuality(context, *image, &layer.Layer, geometry.TileSize)};

        auto drawResult = context.DrawTiledImage(
          *image, RectF(geometry.DestinationRect), PointF(ToLayoutPoint(geometry.RelativePhase())),
          SizeF(geometry.TileSize), SizeF(geometry.SpaceSize), options);
        if (drawResult == ImageDrawResult::DidRequestDecoding)
        {
          krys_debug_assert(bgImage->HasCachedImage());
          bgImage->GetCachedImage()->AddClientWaitingForAsyncDecoding(_renderer.GetCachedImageClient());
        }

        if (!context.PaintingDisabled() && _renderer.GetElement())
        {
          _renderer.GetElement()->SetHasEverPaintedImages(true);
        }

        // FIXME: Painted image bookkeeping for largest contentful paint (didPaintImage), once there are paint
        // milestones.
      }
    }
  }

  void BackgroundPainter::ClipRoundedInnerRect(GraphicsContext &context, const RoundedRect &clipRect) noexcept
  {
    if (!clipRect.IsRenderable()) KRYS_UNLIKELY
    {
      auto adjustedClipRect = clipRect;
      adjustedClipRect.AdjustRadii();
      context.ClipRoundedRect(adjustedClipRect);
      return;
    }

    context.ClipRoundedRect(clipRect);
  }

  namespace
  {
    KRYS_NODISCARD Maybe<LayoutUnit> GetSpace(LayoutUnit areaSize, LayoutUnit tileSize) noexcept
    {
      if (int32 numberOfTiles = (areaSize / tileSize).ToInt(); numberOfTiles > 1)
      {
        return (areaSize - numberOfTiles * tileSize) / (numberOfTiles - 1);
      }
      return std::nullopt;
    }

    void PixelSnapBackgroundImageGeometryForPainting(LayoutRect &destinationRect, LayoutSize &tileSize,
                                                     LayoutSize &phase, LayoutSize &space,
                                                     float scaleFactor) noexcept
    {
      tileSize = LayoutSize(
        SnapRectToDevicePixels(LayoutRect(destinationRect.Location(), tileSize), scaleFactor).Size());
      phase =
        LayoutSize(SnapRectToDevicePixels(LayoutRect(destinationRect.Location(), phase), scaleFactor).Size());
      space = LayoutSize(SnapRectToDevicePixels(LayoutRect(LayoutPoint(), space), scaleFactor).Size());
      destinationRect = LayoutRect(SnapRectToDevicePixels(destinationRect, scaleFactor));
    }
  }

  BackgroundImageGeometry BackgroundPainter::CalculateFillLayerImageGeometry(
    const RenderBoxModelObject &renderer, const RenderLayerModelObject *paintContainer,
    const css::computed::BackgroundLayer &fillLayer, const LayoutPoint &paintOffset,
    const LayoutRect &borderBoxRect, Maybe<css::computed::FillBox> overrideOrigin) noexcept
  {
    return CalculateFillLayerImageGeometryImpl(renderer, paintContainer, fillLayer, paintOffset,
                                               borderBoxRect, overrideOrigin);
  }

  BackgroundImageGeometry BackgroundPainter::CalculateFillLayerImageGeometry(
    const RenderBoxModelObject &renderer, const RenderLayerModelObject *paintContainer,
    const css::computed::MaskLayer &fillLayer, const LayoutPoint &paintOffset,
    const LayoutRect &borderBoxRect, Maybe<css::computed::FillBox> overrideOrigin) noexcept
  {
    return CalculateFillLayerImageGeometryImpl(renderer, paintContainer, fillLayer, paintOffset,
                                               borderBoxRect, overrideOrigin);
  }

  template <typename TLayer>
  BackgroundImageGeometry BackgroundPainter::CalculateFillLayerImageGeometryImpl(
    const RenderBoxModelObject &renderer, const RenderLayerModelObject *paintContainer,
    const TLayer &fillLayer, const LayoutPoint &paintOffset, const LayoutRect &borderBoxRect,
    Maybe<css::computed::FillBox> overrideOrigin) noexcept
  {
    auto &view = renderer.View();

    LayoutUnit left;
    LayoutUnit top;
    LayoutSize positioningAreaSize;
    // Determine the background positioning area and set destination rect to the background painting area.
    // Destination rect will be adjusted later if the background is non-repeating.
    auto *enclosingLayer = renderer.EnclosingLayer();
    bool isTransformed =
      renderer.IsTransformed() || (enclosingLayer && enclosingLayer->HasTransformedAncestor());
    bool fixedAttachment =
      fillLayer.GetAttachment() == css::computed::FillAttachment::FixedBackground && !isTransformed;

    LayoutRect destinationRect(borderBoxRect);
    float deviceScaleFactor = renderer.GetDocument().DeviceScaleFactor();
    if (!fixedAttachment)
    {
      LayoutUnit right;
      LayoutUnit bottom;
      // Scroll and Local.
      auto fillLayerOrigin = css::computed::ToVisualBox(overrideOrigin.value_or(fillLayer.GetOrigin()));
      if (fillLayerOrigin != css::computed::FillBox::BorderBox)
      {
        left = renderer.BorderLeft();
        right = renderer.BorderRight();
        top = renderer.BorderTop();
        bottom = renderer.BorderBottom();
        if (fillLayerOrigin == css::computed::FillBox::ContentBox)
        {
          left += renderer.PaddingLeft();
          right += renderer.PaddingRight();
          top += renderer.PaddingTop();
          bottom += renderer.PaddingBottom();
        }
      }

      // The background of the box generated by the root element covers the entire canvas including
      // its margins. Since those were added in already, we have to factor them out when computing
      // the background positioning area.
      if (renderer.IsDocumentElementRenderer())
      {
        positioningAreaSize = Downcast<RenderBox>(renderer).Size() - LayoutSize(left + right, top + bottom);
        positioningAreaSize =
          LayoutSize(SnapSizeToDevicePixel(positioningAreaSize, LayoutPoint(), deviceScaleFactor));
        if (view.FrameView().HasExtendedBackgroundRectForPainting())
        {
          LayoutRect extendedBackgroundRect =
            LayoutRect(view.FrameView().ExtendedBackgroundRectForPainting());
          left += (renderer.MarginLeft() - extendedBackgroundRect.X());
          top += (renderer.MarginTop() - extendedBackgroundRect.Y());
        }
      }
      else
      {
        positioningAreaSize = borderBoxRect.Size() - LayoutSize(left + right, top + bottom);
        positioningAreaSize = LayoutSize(
          SnapRectToDevicePixels(LayoutRect(paintOffset, positioningAreaSize), deviceScaleFactor).Size());
      }
    }
    else
    {
      // FIXME: Fixed backgrounds painted relative to the document (fixedBackgroundsPaintRelativeToDocument, a
      // setting off by default), and the obscured content insets and page scale the viewport doesn't have.
      LayoutRect viewportRect;
      auto &frameView = view.FrameView();
      bool useFixedLayout = frameView.UseFixedLayout() && !frameView.FixedLayoutSize().IsEmpty();

      if (useFixedLayout)
      {
        // Use the fixedLayoutSize() when useFixedLayout() because the rendering will scale
        // down the frameView to to fit in the current viewport.
        viewportRect.SetSize(LayoutSize(frameView.FixedLayoutSize()));
      }
      else
      {
        viewportRect.SetSize(LayoutSize(frameView.SizeForVisibleContent()));
      }

      if (!renderer.FixedBackgroundPaintsInLocalCoordinates())
      {
        viewportRect.SetLocation(LayoutPoint(frameView.DocumentScrollPositionRelativeToViewOrigin()));
      }

      if (paintContainer)
      {
        viewportRect.MoveBy(LayoutPoint(-paintContainer->LocalToAbsolute(PointF())));
      }

      destinationRect = viewportRect;
      positioningAreaSize = destinationRect.Size();
      positioningAreaSize = LayoutSize(
        SnapRectToDevicePixels(LayoutRect(destinationRect.Location(), positioningAreaSize), deviceScaleFactor)
          .Size());
    }

    LayoutSize tileSize = CalculateFillTileSize(renderer, fillLayer, positioningAreaSize);

    auto backgroundRepeatX = fillLayer.GetRepeat().X();
    auto backgroundRepeatY = fillLayer.GetRepeat().Y();
    LayoutUnit availableWidth = positioningAreaSize.Width() - tileSize.Width();
    LayoutUnit availableHeight = positioningAreaSize.Height() - tileSize.Height();

    LayoutSize spaceSize;
    LayoutSize phase;
    auto computedXPosition =
      css::ToUsed<LayoutUnit>(fillLayer.GetPositionX(), availableWidth, renderer.Style().UsedZoomForLength());
    if (backgroundRepeatX == css::computed::FillRepeat::Round && positioningAreaSize.Width() > 0
        && tileSize.Width() > 0)
    {
      int32 numTiles = std::max(1, RoundToInt(positioningAreaSize.Width() / tileSize.Width()));
      if (!fillLayer.GetSize().SpecifiedHeight() && backgroundRepeatY != css::computed::FillRepeat::Round)
      {
        tileSize.SetHeight(tileSize.Height() * positioningAreaSize.Width() / (numTiles * tileSize.Width()));
      }

      tileSize.SetWidth(positioningAreaSize.Width() / numTiles);
      phase.SetWidth(LayoutUnit(
        tileSize.Width()
          ? tileSize.Width() - std::fmodf((computedXPosition + left).ToFloat(), tileSize.Width().ToFloat())
          : 0));
    }

    auto computedYPosition = css::ToUsed<LayoutUnit>(fillLayer.GetPositionY(), availableHeight,
                                                     renderer.Style().UsedZoomForLength());
    if (backgroundRepeatY == css::computed::FillRepeat::Round && positioningAreaSize.Height() > 0
        && tileSize.Height() > 0)
    {
      int32 numTiles = std::max(1, RoundToInt(positioningAreaSize.Height() / tileSize.Height()));
      if (!fillLayer.GetSize().SpecifiedWidth() && backgroundRepeatX != css::computed::FillRepeat::Round)
      {
        tileSize.SetWidth(tileSize.Width() * positioningAreaSize.Height() / (numTiles * tileSize.Height()));
      }

      tileSize.SetHeight(positioningAreaSize.Height() / numTiles);
      phase.SetHeight(LayoutUnit(
        tileSize.Height()
          ? tileSize.Height() - std::fmodf((computedYPosition + top).ToFloat(), tileSize.Height().ToFloat())
          : 0));
    }

    if (backgroundRepeatX == css::computed::FillRepeat::Repeat)
    {
      phase.SetWidth(LayoutUnit(
        tileSize.Width()
          ? tileSize.Width() - std::fmodf((computedXPosition + left).ToFloat(), tileSize.Width().ToFloat())
          : 0));
      spaceSize.SetWidth(0);
    }
    else if (backgroundRepeatX == css::computed::FillRepeat::Space && tileSize.Width() > 0)
    {
      if (auto space = GetSpace(positioningAreaSize.Width(), tileSize.Width()))
      {
        LayoutUnit actualWidth = tileSize.Width() + *space;
        computedXPosition = 0;
        spaceSize.SetWidth(*space);
        spaceSize.SetHeight(0);
        phase.SetWidth(LayoutUnit(
          actualWidth ? actualWidth - std::fmodf((computedXPosition + left).ToFloat(), actualWidth.ToFloat())
                      : 0));
      }
      else
      {
        backgroundRepeatX = css::computed::FillRepeat::NoRepeat;
      }
    }

    if (backgroundRepeatX == css::computed::FillRepeat::NoRepeat)
    {
      LayoutUnit xOffset = left + computedXPosition;
      if (xOffset > 0)
      {
        destinationRect.Move(xOffset, 0_lu);
      }
      xOffset = std::min<LayoutUnit>(xOffset, 0);
      phase.SetWidth(-xOffset);
      destinationRect.SetWidth(tileSize.Width() + xOffset);
      spaceSize.SetWidth(0);
    }

    if (backgroundRepeatY == css::computed::FillRepeat::Repeat)
    {
      phase.SetHeight(LayoutUnit(
        tileSize.Height()
          ? tileSize.Height() - std::fmodf((computedYPosition + top).ToFloat(), tileSize.Height().ToFloat())
          : 0));
      spaceSize.SetHeight(0);
    }
    else if (backgroundRepeatY == css::computed::FillRepeat::Space && tileSize.Height() > 0)
    {
      if (auto space = GetSpace(positioningAreaSize.Height(), tileSize.Height()))
      {
        LayoutUnit actualHeight = tileSize.Height() + *space;
        computedYPosition = 0;
        spaceSize.SetHeight(*space);
        phase.SetHeight(LayoutUnit(
          actualHeight
            ? actualHeight - std::fmodf((computedYPosition + top).ToFloat(), actualHeight.ToFloat())
            : 0));
      }
      else
      {
        backgroundRepeatY = css::computed::FillRepeat::NoRepeat;
      }
    }

    if (backgroundRepeatY == css::computed::FillRepeat::NoRepeat)
    {
      LayoutUnit yOffset = top + computedYPosition;
      if (yOffset > 0)
      {
        destinationRect.Move(0_lu, yOffset);
      }
      yOffset = std::min<LayoutUnit>(yOffset, 0);
      phase.SetHeight(-yOffset);
      destinationRect.SetHeight(tileSize.Height() + yOffset);
      spaceSize.SetHeight(0);
    }

    if (fixedAttachment)
    {
      LayoutPoint attachmentPoint = borderBoxRect.Location();
      phase.Expand(std::max<LayoutUnit>(attachmentPoint.X() - destinationRect.X(), 0),
                   std::max<LayoutUnit>(attachmentPoint.Y() - destinationRect.Y(), 0));
    }

    destinationRect.Intersect(borderBoxRect);

    auto tileSizeWithoutPixelSnapping = tileSize;
    PixelSnapBackgroundImageGeometryForPainting(destinationRect, tileSize, phase, spaceSize,
                                                deviceScaleFactor);

    return BackgroundImageGeometry(destinationRect, tileSizeWithoutPixelSnapping, tileSize, phase, spaceSize,
                                   fixedAttachment);
  }

  template <typename TLayer>
  LayoutSize BackgroundPainter::CalculateFillTileSize(const RenderBoxModelObject &renderer,
                                                      const TLayer &fillLayer,
                                                      const LayoutSize &positioningAreaSize) noexcept
  {
    auto image = fillLayer.GetImage().TryStyleImage();
    auto devicePixelSize = LayoutUnit {1.0 / renderer.GetDocument().DeviceScaleFactor()};

    LayoutSize imageIntrinsicSize;
    if (image)
    {
      imageIntrinsicSize = renderer.CalculateImageIntrinsicDimensions(
        image.get(), positioningAreaSize, RenderBoxModelObject::ScaleByUsedZoom::Yes);
      imageIntrinsicSize.Scale(1 / image->ImageScaleFactor(), 1 / image->ImageScaleFactor());
    }
    else
    {
      imageIntrinsicSize = positioningAreaSize;
    }

    auto handleKeyword = [&](bool isContain) -> LayoutSize
    {
      // Scale computation needs higher precision than what LayoutUnit can offer.
      SizeF localImageIntrinsicSize = SizeF(imageIntrinsicSize);
      SizeF localPositioningAreaSize = SizeF(positioningAreaSize);

      float horizontalScaleFactor = localImageIntrinsicSize.Width()
                                      ? (localPositioningAreaSize.Width() / localImageIntrinsicSize.Width())
                                      : 1;
      float verticalScaleFactor = localImageIntrinsicSize.Height()
                                    ? (localPositioningAreaSize.Height() / localImageIntrinsicSize.Height())
                                    : 1;
      float scaleFactor = isContain ? std::min(horizontalScaleFactor, verticalScaleFactor)
                                    : std::max(horizontalScaleFactor, verticalScaleFactor);

      if (localImageIntrinsicSize.IsEmpty())
      {
        return {};
      }

      return LayoutSize(localImageIntrinsicSize.Scaled(scaleFactor)
                          .ExpandedTo(SizeF(devicePixelSize.ToFloat(), devicePixelSize.ToFloat())));
    };

    return fillLayer.GetSize().SwitchOn(
      [&](const css::keywords::Cover &) { return handleKeyword(false); },
      [&](const css::keywords::Contain &) { return handleKeyword(true); },
      [&](const css::computed::BackgroundSize::LengthSize &size)
      {
        auto tileSize = positioningAreaSize;

        const auto &layerWidth = size->Width();
        const auto &layerHeight = size->Height();

        if (auto fixed = layerWidth.TryFixed())
        {
          tileSize.SetWidth(css::ToUsed<LayoutUnit>(*fixed, renderer.Style().UsedZoomForLength()));
        }
        else if (layerWidth.IsPercentOrCalculated())
        {
          auto resolvedWidth = css::ToUsed<LayoutUnit>(layerWidth, positioningAreaSize.Width(),
                                                       renderer.Style().UsedZoomForLength());
          // Non-zero resolved value should always produce some content.
          tileSize.SetWidth(!resolvedWidth ? resolvedWidth : std::max(devicePixelSize, resolvedWidth));
        }

        if (auto fixed = layerHeight.TryFixed())
        {
          tileSize.SetHeight(css::ToUsed<LayoutUnit>(*fixed, renderer.Style().UsedZoomForLength()));
        }
        else if (layerHeight.IsPercentOrCalculated())
        {
          auto resolvedHeight = css::ToUsed<LayoutUnit>(layerHeight, positioningAreaSize.Height(),
                                                        renderer.Style().UsedZoomForLength());
          // Non-zero resolved value should always produce some content.
          tileSize.SetHeight(!resolvedHeight ? resolvedHeight : std::max(devicePixelSize, resolvedHeight));
        }

        // If one of the values is auto we have to use the appropriate
        // scale to maintain our aspect ratio.
        bool hasNaturalAspectRatio = image && image->ImageHasNaturalDimensions();
        if (layerWidth.IsAuto() && !layerHeight.IsAuto())
        {
          if (hasNaturalAspectRatio && imageIntrinsicSize.Height())
          {
            tileSize.SetWidth(imageIntrinsicSize.Width() * tileSize.Height() / imageIntrinsicSize.Height());
          }
        }
        else if (!layerWidth.IsAuto() && layerHeight.IsAuto())
        {
          if (hasNaturalAspectRatio && imageIntrinsicSize.Width())
          {
            tileSize.SetHeight(imageIntrinsicSize.Height() * tileSize.Width() / imageIntrinsicSize.Width());
          }
        }
        else if (layerWidth.IsAuto() && layerHeight.IsAuto())
        {
          // If both width and height are auto, use the image's intrinsic size.
          tileSize = imageIntrinsicSize;
        }

        tileSize.ClampNegativeToZero();
        return tileSize;
      });
  }

  void BackgroundPainter::PaintBoxShadow(const LayoutRect &paintRect, const css::ComputedStyle &style,
                                         css::computed::ShadowStyle shadowStyle,
                                         RectEdges<bool> closedEdges) const noexcept
  {
    PaintBoxShadow(_paintInfo.Context(), Document().DeviceScaleFactor(), paintRect, style, shadowStyle,
                   closedEdges, _paintInfo.Rect);
  }

  void BackgroundPainter::PaintBoxShadow(GraphicsContext &context, float deviceScaleFactor,
                                         const LayoutRect &paintRect, const css::ComputedStyle &style,
                                         css::computed::ShadowStyle shadowStyle, RectEdges<bool> closedEdges,
                                         const LayoutRect &dirtyRect) noexcept
  {
    // FIXME: Deal with border-image. Would be great to use border-image as a mask.
    if (context.PaintingDisabled() || style.BoxShadow().IsNone())
    {
      return;
    }

    const auto borderShape = BorderShape::ShapeForBorderRect(style, paintRect, closedEdges);

    bool hasBorderRadius = css::computed::HasBorderRadius(style);

    bool hasOpaqueBackground = style.ColorResolvingCurrentColor(css::PropertyId::BackgroundColor).IsOpaque();
    const auto &zoomFactor = style.UsedZoomForLength();
    for (const auto &shadow : style.BoxShadow())
    {
      if (css::computed::GetShadowStyle(shadow) != shadowStyle)
      {
        continue;
      }

      LayoutSize shadowOffset(LayoutUnit(shadow.Location->x().ResolveZoom(zoomFactor)),
                              LayoutUnit(shadow.Location->y().ResolveZoom(zoomFactor)));
      LayoutUnit shadowPaintingExtent = css::computed::PaintingExtent(shadow, zoomFactor);
      LayoutUnit shadowSpread = LayoutUnit(shadow.Spread.ResolveZoom(zoomFactor));
      auto shadowRadius = shadow.Blur.ResolveZoom(zoomFactor);

      if (shadowOffset.IsZero() && !shadowRadius && !shadowSpread)
      {
        continue;
      }

      auto shadowColor = style.ColorResolvingCurrentColor(shadow.Color);

      auto shouldInflateBorderRect = [&]()
      {
        if (!hasOpaqueBackground)
        {
          return false;
        }

        // FIXME: The function to decide on the policy based on the transform should be a named function.
        // FIXME: It's not clear if this check is right. What about integral scale factors?
        auto transform = context.GetTransform();
        if (transform.A() != 1 || (transform.D() != 1 && transform.D() != -1) || transform.B()
            || transform.C())
        {
          return true;
        }

        return false;
      };

      if (!css::computed::IsInset(shadow))
      {
        auto shadowShape = [&]
        {
          if (!shadowSpread)
          {
            return borderShape;
          }

          if (shadowSpread > 0)
          {
            auto spreadRect = paintRect;
            spreadRect.Inflate(shadowSpread);
            return BorderShape::ShapeForOutsetRect(style, paintRect, spreadRect, {}, closedEdges);
          }

          auto spreadRect = paintRect;
          auto inflateX = std::max(shadowSpread, -paintRect.Width() / 2);
          auto inflateY = std::max(shadowSpread, -paintRect.Height() / 2);
          spreadRect.Inflate(LayoutSize {inflateX, inflateY});
          return BorderShape::ShapeForInsetRect(style, paintRect, spreadRect /* , closedEdges*/);
        }();

        if (shadowShape.IsEmpty())
        {
          continue;
        }

        // If the box is opaque, it is unnecessary to clip it out. However, doing so saves time
        // when painting the shadow. On the other hand, it introduces subpixel gaps along the
        // corners. Those are avoided by insetting the clipping path by one pixel.
        auto adjustedBorderShape = borderShape;
        if (shouldInflateBorderRect())
        {
          adjustedBorderShape.Inflate(-1_lu);
        }

        auto shadowRect = paintRect;
        shadowRect.Inflate(shadowPaintingExtent + shadowSpread);
        shadowRect.Move(shadowOffset);

        if (!closedEdges.Left())
        {
          shadowRect.ShiftXEdgeTo(paintRect.X());
        }

        if (!closedEdges.Top())
        {
          shadowRect.ShiftYEdgeTo(paintRect.Y());
        }

        if (!closedEdges.Right())
        {
          shadowRect.ShiftMaxXEdgeTo(paintRect.MaxX());
        }

        if (!closedEdges.Bottom())
        {
          shadowRect.ShiftMaxYEdgeTo(paintRect.MaxY());
        }

        auto pixelSnappedShadowRect = SnapRectToDevicePixels(shadowRect, deviceScaleFactor);

        GraphicsContextStateSaver stateSaver(context);
        context.Clip(pixelSnappedShadowRect);

        // Move the fill just outside the clip, adding at least 1 pixel of separation so that the fill does
        // not bleed in (due to antialiasing) if the context is transformed.
        LayoutUnit xOffset = paintRect.Width() + std::max<LayoutUnit>(0, shadowOffset.Width())
                             + shadowPaintingExtent + 2 * shadowSpread + LayoutUnit(1);
        LayoutSize extraOffset(xOffset.Ceil(), 0);
        shadowOffset -= extraOffset;
        shadowShape.Move(extraOffset);

        auto pixelSnappedFillRect = shadowShape.SnappedOuterRect(deviceScaleFactor);

        LayoutPoint shadowRectOrigin = shadowShape.BorderRect().Location() + shadowOffset;
        PointF snappedShadowOrigin = PointF(RoundToDevicePixel(shadowRectOrigin.X(), deviceScaleFactor),
                                            RoundToDevicePixel(shadowRectOrigin.Y(), deviceScaleFactor));
        SizeF snappedShadowOffset = snappedShadowOrigin - pixelSnappedFillRect.Location();

        context.SetDropShadow({.Offset = snappedShadowOffset,
                               .BlurRadius = {shadowRadius, shadowRadius},
                               .Colour = shadowColor.ToColourTypeLossy<SRGBA<uint8>>()});

        adjustedBorderShape.ClipOutOuterShape(context, deviceScaleFactor);

        if (hasBorderRadius)
        {
          auto influenceShape = BorderShape::ShapeForBorderRect(style, shadowRect);
          auto influenceRadii = influenceShape.Radii();
          influenceRadii.Expand(2 * shadowPaintingExtent + shadowSpread);
          influenceShape.SetRadii(influenceRadii);

          if (influenceShape.OuterShapeContains(dirtyRect))
          {
            context.FillRect(shadowShape.SnappedOuterRect(deviceScaleFactor), Colour::black);
          }
          else
          {
            shadowShape.FillOuterShape(context, Colour::black, deviceScaleFactor);
          }
        }
        else
        {
          context.FillRect(pixelSnappedFillRect, Colour::black);
        }
      }
      else
      {
        // Inset shadow.
        auto borderWidthsWithSpread = borderShape.BorderWidths() + RectEdges<LayoutUnit> {shadowSpread};

        auto outerRectExpandedToObscureOpenEdges = paintRect;

        auto shadowInfluence = shadowPaintingExtent + shadowSpread;
        if (!closedEdges.Left())
        {
          outerRectExpandedToObscureOpenEdges.ShiftXEdgeBy(
            -(std::max<LayoutUnit>(shadowOffset.Width(), 0) + shadowInfluence));
        }
        if (!closedEdges.Top())
        {
          outerRectExpandedToObscureOpenEdges.ShiftYEdgeBy(
            -(std::max<LayoutUnit>(shadowOffset.Height(), 0) + shadowInfluence));
        }
        if (!closedEdges.Right())
        {
          outerRectExpandedToObscureOpenEdges.SetWidth(outerRectExpandedToObscureOpenEdges.Width()
                                                       - std::min<LayoutUnit>(shadowOffset.Width(), 0)
                                                       + shadowInfluence);
        }
        if (!closedEdges.Bottom())
        {
          outerRectExpandedToObscureOpenEdges.SetHeight(outerRectExpandedToObscureOpenEdges.Height()
                                                        - std::min<LayoutUnit>(shadowOffset.Height(), 0)
                                                        + shadowInfluence);
        }

        auto shapeForInnerHole =
          BorderShape(outerRectExpandedToObscureOpenEdges, borderWidthsWithSpread, borderShape.Radii());
        if (shapeForInnerHole.SnappedInnerRect(deviceScaleFactor).IsEmpty())
        {
          shapeForInnerHole.FillOuterShape(context, shadowColor, deviceScaleFactor);
          continue;
        }

        auto areaCastingShadowInHole = [](const LayoutRect &holeRect, LayoutUnit shadowExtent,
                                          LayoutUnit shadowSpread, const LayoutSize &shadowOffset)
        {
          auto bounds = holeRect;
          bounds.Inflate(shadowExtent);

          if (shadowSpread < 0)
          {
            bounds.Inflate(-shadowSpread);
          }

          LayoutRect offsetBounds = bounds;
          offsetBounds.Move(-shadowOffset);
          return UnionRect(bounds, offsetBounds);
        };

        auto fillColor = shadowColor.OpaqueColour();
        auto shadowCastingRect = areaCastingShadowInHole(borderShape.InnerEdgeRect(), shadowPaintingExtent,
                                                         shadowSpread, shadowOffset);

        GraphicsContextStateSaver stateSaver(context);

        borderShape.ClipToInnerShape(context, deviceScaleFactor);

        LayoutUnit xOffset = 2 * paintRect.Width() + std::max<LayoutUnit>(0, shadowOffset.Width())
                             + shadowPaintingExtent - 2 * shadowSpread + LayoutUnit(1);
        LayoutSize extraOffset(xOffset.Ceil(), 0);

        context.Translate(SizeF(extraOffset));
        shadowOffset -= extraOffset;

        auto snappedShadowOffset = RoundSizeToDevicePixels(shadowOffset, deviceScaleFactor);
        context.SetDropShadow({.Offset = snappedShadowOffset,
                               .BlurRadius = {shadowRadius, shadowRadius},
                               .Colour = shadowColor.ToColourTypeLossy<SRGBA<uint8>>()});

        shapeForInnerHole.FillRectWithInnerHoleShape(context, shadowCastingRect, fillColor,
                                                     deviceScaleFactor);
      }
    }
  }

  bool BackgroundPainter::BoxShadowShouldBeAppliedToBackground(
    const RenderBoxModelObject &renderer, const LayoutPoint &, BleedAvoidance bleedAvoidance,
    const inline_iterator::InlineBoxIterator &inlineBox) noexcept
  {
    if (bleedAvoidance != BleedAvoidance::None)
    {
      return false;
    }

    const auto &style = renderer.Style();

    if (css::computed::IsNativeAppearance(style.UsedAppearance()))
    {
      return false;
    }

    bool hasOneNormalBoxShadow = false;
    for (const auto &currentShadow : style.BoxShadow())
    {
      if (css::computed::IsInset(currentShadow))
      {
        continue;
      }

      if (hasOneNormalBoxShadow)
      {
        return false;
      }
      hasOneNormalBoxShadow = true;

      if (!currentShadow.Spread.IsZero())
      {
        return false;
      }
    }

    if (!hasOneNormalBoxShadow)
    {
      return false;
    }

    Colour backgroundColor = style.ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
    if (!backgroundColor.IsOpaque())
    {
      return false;
    }

    const auto &lastBackgroundLayer = style.BackgroundLayers().UsedLast();

    if (lastBackgroundLayer.GetClip() != css::computed::FillBox::BorderBox)
    {
      return false;
    }

    auto image = lastBackgroundLayer.GetImage().TryStyleImage();
    if (image && css::computed::HasBorderRadius(style))
    {
      return false;
    }

    auto applyToInlineBox = [&]
    {
      // The checks here match how paintFillLayer() decides whether to clip (if it does, the shadow
      // would be clipped out, so it has to be drawn separately).
      if (inlineBox->IsRootInlineBox())
      {
        return true;
      }
      if (!inlineBox->NextInlineBoxLineLeftward() && !inlineBox->NextInlineBoxLineRightward())
      {
        return true;
      }
      const auto &renderer = inlineBox->Renderer();
      bool hasFillImage = image && image->CanRender(&renderer, renderer.Style().UsedZoom());
      return !hasFillImage && !css::computed::HasBorderRadius(renderer.Style());
    };

    if (inlineBox && !applyToInlineBox())
    {
      return false;
    }

    if (renderer.HasNonVisibleOverflow()
        && lastBackgroundLayer.GetAttachment() == css::computed::FillAttachment::LocalBackground)
    {
      return false;
    }

    if (Is<RenderTableCell>(renderer))
    {
      return false;
    }

    // FIXME: Images whose foreground obscures their background (RenderImage::backgroundIsKnownToBeObscured).

    return true;
  }

  const web::Document &BackgroundPainter::Document() const noexcept
  {
    return _renderer.GetDocument();
  }

  const RenderView &BackgroundPainter::View() const noexcept
  {
    return _renderer.View();
  }
}
