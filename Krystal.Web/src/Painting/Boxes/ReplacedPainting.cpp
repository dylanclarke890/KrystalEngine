#include "Krystal.Web/Painting/Boxes/ReplacedPainting.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/BoxLayout/Floats/BoxLayoutShape.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/Images/StyleImage.hpp"
#include "Krystal.Web/CSS/Images/Used/ObjectFit.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskLayer.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/HTML/Canvas/CanvasRenderingContext.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Painting/Boxes/BackgroundPainting.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/ImageQualityController.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImageForContainer.hpp"

#include <algorithm>
#include <cmath>

namespace krys::web::painting
{
  namespace
  {
    /// @brief The image @p fragment shows: its generated image drawn into @p rect, or else its box's.
    KRYS_NODISCARD RefPtr<Image> FragmentImage(const GraphicsContext &context,
                                               const layout::BoxFragment &fragment,
                                               const RectF &rect) noexcept
    {
      if (fragment.RareData().GeneratedImage)
      {
        return fragment.RareData().GeneratedImage->ImageForStyle(fragment.GeneratingBox->Style(), rect.Size(),
                                                                 context);
      }
      const auto &box = Downcast<layout::ElementBox>(*fragment.GeneratingBox);
      auto image = ShareRefPtr(box.GetImage());
      auto *svgImage = image ? DynamicDowncast<SVGImage>(*image) : nullptr;
      auto size = SizeF(SizeI(rect.Size()));
      if (!svgImage || size.IsEmpty())
      {
        return image;
      }
      // An SVG image is laid out at the size it's drawn at, showing the view its URL's fragment names.
      auto zoom = box.Style().UsedZoom();
      return SVGImageForContainer::Create(svgImage, size.Scaled(1.f / zoom), zoom, box.ImageUrl());
    }
  }

  void PaintListMarker(GraphicsContext &context, const layout::BoxFragment &fragment,
                       const LayoutRect &borderBox, float deviceScaleFactor,
                       const Maybe<Colour> &selectionColour) noexcept
  {
    const auto &style = fragment.GeneratingBox->Style();
    if (!IsFragmentVisible(style))
    {
      return;
    }
    auto paintSelection = [&]
    {
      if (selectionColour)
      {
        context.FillRect(RectF(SnappedRectI(borderBox)), *selectionColour);
      }
    };
    if (const auto &marker = Downcast<layout::ElementBox>(*fragment.GeneratingBox);
        marker.IsListMarkerImage())
    {
      if (auto image = FragmentImage(context, fragment, RectF(borderBox));
          image && !image->IsNull() && !borderBox.IsEmpty())
      {
        (void)context.DrawImage(*image, RectF(borderBox),
                                ImagePaintingOptions {FragmentImageOrientation(style)});
      }
      paintSelection();
      return;
    }
    paintSelection();
    auto colour = style.ColorResolvingCurrentColor(css::PropertyId::Color);
    const auto &metrics = style.MetricsOfPrimaryFont();
    const auto &listStyleType = style.ListStyleType();
    if (listStyleType.IsDisc() || listStyleType.IsCircle() || listStyleType.IsSquare())
    {
      auto ascent = std::round(metrics.Ascent);
      auto bulletWidth = (ascent * 2 / 3 + 1) / 2;
      auto rect =
        RectF(borderBox.X().ToFloat() + 1, borderBox.Y().ToFloat() + 3 * (ascent - ascent * 2 / 3) / 2,
              bulletWidth, bulletWidth);
      context.SetFillColor(colour);
      if (listStyleType.IsDisc())
      {
        context.FillEllipse(rect);
      }
      else if (listStyleType.IsCircle())
      {
        context.SetStrokeColor(colour);
        context.SetStrokeThickness(1.f);
        context.StrokeEllipse(rect);
      }
      else
      {
        context.FillRect(rect, colour);
      }
      return;
    }
    if (fragment.RareData().MarkerText.empty())
    {
      return;
    }
    auto origin = PointF(borderBox.X().ToFloat(), borderBox.Y().ToFloat() + std::round(metrics.Ascent));
    origin = RoundPointToDevicePixels(LayoutPoint(origin), deviceScaleFactor, true);
    context.SetFillColor(colour);
    (void)style.GetFontCascade().DrawText(context, TextRun {.Text = fragment.RareData().MarkerText}, origin);
  }

  namespace
  {
    /// @brief Paints what a missing image's @p fragment, whose border box is @p borderBox, shows, as the
    /// render tree's images do: a light grey outline in its content box, with the broken image icon centred
    /// in it if it failed and has no alternative text, and its alternative text at its top, each if it fits.
    void PaintMissingImage(GraphicsContext &context, const layout::BoxFragment &fragment,
                           const LayoutRect &borderBox, float deviceScaleFactor) noexcept
    {
      // FIXME: Vertical writing modes.
      const auto &missingImage = *fragment.RareData().MissingImage;
      const auto &style = fragment.GeneratingBox->Style();
      auto contentBox = fragment.ContentBoxRect;
      contentBox.MoveBy(borderBox.Location());
      auto contentSize = contentBox.Size();
      if (contentSize.Width() <= 2 || contentSize.Height() <= 2)
      {
        return;
      }
      auto outlineWidth = LayoutUnit(1 / deviceScaleFactor);
      context.SetLineStyle(LineStyle::Solid);
      context.SetStrokeColor(Colour::lightGray);
      context.SetFillColor(Colour::transparentBlack);
      context.DrawRect(SnapRectToDevicePixels(contentBox, deviceScaleFactor), outlineWidth.ToFloat());

      // Inside the outline.
      auto usableSize = contentSize - LayoutSize(2 * outlineWidth, 2 * outlineWidth);
      auto iconOffset = Maybe<LayoutSize> {};
      if (missingImage.ShowsBrokenImage && missingImage.AltText.empty())
      {
        auto [brokenImage, scaleFactor] = CachedImage::BrokenImage(deviceScaleFactor);
        auto iconSize = brokenImage->Size();
        iconSize.Scale(1 / scaleFactor);
        if (usableSize.Width() >= brokenImage->Width() && usableSize.Height() >= brokenImage->Height())
        {
          auto centreX = std::max(0_lu, LayoutUnit((usableSize.Width() - iconSize.Width()) / 2));
          auto centreY = std::max(0_lu, LayoutUnit((usableSize.Height() - iconSize.Height()) / 2));
          iconOffset = LayoutSize(centreX + outlineWidth, centreY + outlineWidth);
          auto iconRect = LayoutRect(contentBox.Location() + *iconOffset, LayoutSize(iconSize));
          (void)context.DrawImage(*brokenImage, SnapRectToDevicePixels(iconRect, deviceScaleFactor));
        }
      }
      if (missingImage.AltText.empty())
      {
        return;
      }
      const auto &font = style.GetFontCascade();
      const auto &metrics = font.MetricsOfPrimaryFont();
      auto run = TextRun {.Text = missingImage.AltText,
                          .Direction = style.IsLeftToRightDirection() ? text::TextDirection::LTR
                                                                      : text::TextDirection::RTL};
      auto textWidth = LayoutUnit(font.Width(run));
      auto availableHeight = iconOffset ? iconOffset->Height() : usableSize.Height();
      if (usableSize.Width() < textWidth || availableHeight < metrics.RoundedHeight())
      {
        return;
      }
      // 2px in from the content box's start, past half the padding the image's size has.
      auto x = contentBox.X() + 2 - outlineWidth;
      if (!style.IsLeftToRightDirection())
      {
        x += contentSize.Width() - textWidth;
      }
      auto y = contentBox.Y() + metrics.RoundedAscent() + 2 - outlineWidth;
      context.SetFillColor(style.ColorResolvingCurrentColor(css::PropertyId::Color));
      context.DrawBidiText(font, run, PointF(x.ToFloat(), y.ToFloat()));
    }
  }

  namespace
  {
    /// @brief Whether something around @p box may clip it.
    KRYS_NODISCARD bool IsInClip(const layout::Box &box) noexcept
    {
      for (const auto *around = &box.Parent(); !Is<layout::InitialContainingBlock>(*around);
           around = &around->Parent())
      {
        if (around->ClipsOverflow() || HasClipProperty(*around))
        {
          return true;
        }
      }
      return false;
    }

    /// @brief Shows the pixels of @p fragment 's canvas, if it's one that the GPU draws, in a layer.
    /// @return Whether it could, or else they're to be painted.
    KRYS_NODISCARD bool ShowCanvas(GraphicsContext &context, const layout::BoxFragment &fragment,
                                   const LayoutRect &borderBox, const LayoutRect &contentBox,
                                   const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      const auto &box = Downcast<layout::ElementBox>(*fragment.GeneratingBox);
      const auto &style = box.Style();
      auto *pieces = scope.Pieces && scope.Pieces->Records(context) ? scope.Pieces : nullptr;
      auto *element = pieces ? scope.Tree->GeneratingElement(box) : nullptr;
      auto *canvas = element ? DynamicDowncast<HTMLCanvasElement>(*element) : nullptr;
      if (!canvas || !canvas->RenderingContext() || !canvas->RenderingContext()->DelegatesDisplay()
          || !IsFragmentVisible(style) || (scope.IsClippedOrTransformed && !scope.LayerClips)
          || !pieces->IsOnlyMoved() || HasClipProperty(box))
      {
        return false;
      }
      const auto isFound = scope.Scrollers && scope.Scrollers->Canvases.contains(&fragment);
      if (!isFound && IsInClip(box))
      {
        return false;
      }
      const auto flowClips =
        isFound ? FlowClipsOf(fragment, borderBox.Location(), scope) : List<FragmentOverflowClip> {};
      auto around = flowClips.empty() && !scope.LayerClips
                      ? SmallList<RoundedRect, 2> {}
                      : ClipsAroundLayer(flowClips, scope, deviceScaleFactor);
      const auto image =
        SnappedRectI(LayoutRect(css::used::ObjectFitRect(style, RectF(contentBox), box.ObjectDimensions())));
      auto clip = RoundedRect(RectF(SnappedRectI(contentBox)));
      if (css::computed::HasBorderRadius(style))
      {
        auto border = FragmentBorderWidths(style);
        clip = BorderShape::ShapeForBorderRect(style, borderBox, border + FragmentPadding(fragment, border))
                 .DeprecatedPixelSnappedInnerRoundedRect(deviceScaleFactor);
      }
      const auto isPixelated = style.ImageRendering() == css::computed::ImageRendering::Pixelated
                               || style.ImageRendering() == css::computed::ImageRendering::CrispEdges;
      pieces->AddCanvas(box, *canvas, RectF(image), clip, isPixelated, krys::move(around));
      return true;
    }
  }

  void PaintReplacedContent(GraphicsContext &context, const layout::BoxFragment &fragment,
                            const LayoutRect &borderBox, const FragmentPaintScope &scope,
                            float deviceScaleFactor) noexcept
  {
    if (fragment.RareData().MissingImage)
    {
      if (IsFragmentVisible(fragment.GeneratingBox->Style()))
      {
        PaintMissingImage(context, fragment, borderBox, deviceScaleFactor);
      }
      return;
    }
    auto contentBox = fragment.ContentBoxRect;
    contentBox.MoveBy(borderBox.Location());
    const auto &box = Downcast<layout::ElementBox>(*fragment.GeneratingBox);
    const auto &style = box.Style();
    if (ShowCanvas(context, fragment, borderBox, contentBox, scope, deviceScaleFactor))
    {
      return;
    }
    auto isRounded = css::computed::HasBorderRadius(style);
    GraphicsContextStateSaver roundedStateSaver(context, isRounded);
    if (isRounded)
    {
      // Rounded as its content box is, inside its borders and padding.
      auto border = FragmentBorderWidths(style);
      auto insets = border + FragmentPadding(fragment, border);
      BorderShape::ShapeForBorderRect(style, borderBox, insets).ClipToInnerShape(context, deviceScaleFactor);
    }
    if (fragment.SVG)
    {
      // What's in it may be visible though it isn't.
      PaintSVG(context, *fragment.SVG, borderBox, contentBox, scope, deviceScaleFactor);
      return;
    }
    // An image with no natural size, such as a gradient, fills its content box.
    auto isSizeless =
      fragment.RareData().GeneratedImage && !fragment.RareData().GeneratedImage->ImageHasNaturalDimensions();
    auto imageRect = LayoutRect(css::used::ObjectFitRect(
      style, RectF(contentBox), isSizeless ? ImageNaturalDimensions {} : box.ObjectDimensions()));
    auto clips = !contentBox.Contains(imageRect);
    auto *element = scope.Tree->GeneratingElement(box);
    auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    if (auto *canvas = htmlElement ? DynamicDowncast<HTMLCanvasElement>(*htmlElement) : nullptr)
    {
      if (!IsFragmentVisible(style))
      {
        return;
      }
      GraphicsContextStateSaver stateSaver(context, clips);
      if (clips)
      {
        context.Clip(RectF(SnappedRectI(contentBox)));
      }
      InterpolationQualityMaintainer quality(context,
                                             ImageQualityController::InterpolationQualityFromStyle(style));
      // Its pixels are painted, as in a snapshot, rather than shown as the contents of a layer of its own.
      canvas->SetIsSnapshotting(true);
      canvas->Paint(context, imageRect);
      canvas->SetIsSnapshotting(false);
      return;
    }
    auto rect = SnapRectToDevicePixels(imageRect, deviceScaleFactor);
    auto image = FragmentImage(context, fragment, RectF(imageRect));
    if (!image || image->IsNull() || !IsFragmentVisible(style) || contentBox.IsEmpty() || rect.Width() <= 0
        || rect.Height() <= 0)
    {
      return;
    }
    GraphicsContextStateSaver stateSaver(context, clips);
    if (clips)
    {
      context.Clip(RectF(contentBox));
    }
    (void)context.DrawImage(
      *image, rect,
      {FragmentImageOrientation(style), ImageQualityController::InterpolationQualityFor(*image, style)});
  }
}
