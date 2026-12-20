#include "Krystal.Web/Painting/FragmentPainter.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Rendering/Painting/ImageQualityController.hpp"
#include "Krystal.Web/Rendering/Style/StyleGradientImage.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::painting
{
  namespace
  {
    using layout::BoxFragment;

    /// @brief Whether a box with @p style paints itself: its descendants may still, if they're visible.
    KRYS_NODISCARD bool IsFragmentVisible(const css::ComputedStyle &style) noexcept
    {
      return css::used::Visibility(style) == css::computed::Visibility::Visible;
    }

    KRYS_NODISCARD Colour FragmentBackgroundColour(const css::ComputedStyle &style) noexcept
    {
      return style.ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
    }

    /// @brief The box whose background paints the canvas: the root element's, or the body's if the root's is
    /// transparent.
    /// @see https://drafts.csswg.org/css-backgrounds-3/#root-background
    /// @see https://drafts.csswg.org/css-backgrounds-3/#body-background
    KRYS_NODISCARD const layout::Box *CanvasBackgroundBox(const BoxFragment &root) noexcept
    {
      if (root.Children.empty())
      {
        return nullptr;
      }
      const auto &rootElement = root.Children.front();
      if (FragmentBackgroundColour(rootElement.GeneratingBox->Style()).IsVisible())
      {
        return rootElement.GeneratingBox.get();
      }
      for (const auto &child : rootElement.Children)
      {
        if (child.GeneratingBox->IsBodyBox())
        {
          return child.GeneratingBox.get();
        }
      }
      return rootElement.GeneratingBox.get();
    }

    struct FragmentBorderSide
    {
      float Width;
      Colour Colour;
      bool IsPainted;
    };

    KRYS_NODISCARD FragmentBorderSide FragmentBorder(const css::ComputedStyle &style,
                                                     css::PropertyId colourProperty,
                                                     css::computed::BorderStyle borderStyle,
                                                     float width) noexcept
    {
      // FIXME: Paint the other border styles.
      auto colour = style.ColorResolvingCurrentColor(colourProperty);
      return {width, colour,
              borderStyle == css::computed::BorderStyle::Solid && width > 0 && colour.IsVisible()};
    }

    /// @brief Paints the borders of @p rect, with the start and end sides left out of an inline box fragment
    /// that doesn't start or end the box.
    void PaintFragmentBorders(GraphicsContext &context, const css::ComputedStyle &style, const RectF &rect,
                              bool includeLeft = true, bool includeRight = true) noexcept
    {
      auto zoom = style.UsedZoomForLength();
      auto top = FragmentBorder(style, css::PropertyId::BorderTopColor, style.BorderTopStyle(),
                                css::ToUsed<float>(style.BorderTopWidth(), zoom));
      auto right = FragmentBorder(style, css::PropertyId::BorderRightColor, style.BorderRightStyle(),
                                  includeRight ? css::ToUsed<float>(style.BorderRightWidth(), zoom) : 0.f);
      auto bottom = FragmentBorder(style, css::PropertyId::BorderBottomColor, style.BorderBottomStyle(),
                                   css::ToUsed<float>(style.BorderBottomWidth(), zoom));
      auto left = FragmentBorder(style, css::PropertyId::BorderLeftColor, style.BorderLeftStyle(),
                                 includeLeft ? css::ToUsed<float>(style.BorderLeftWidth(), zoom) : 0.f);

      auto outerLeft = rect.X();
      auto outerTop = rect.Y();
      auto outerRight = rect.MaxX();
      auto outerBottom = rect.MaxY();
      auto innerLeft = outerLeft + left.Width;
      auto innerTop = outerTop + top.Width;
      auto innerRight = outerRight - right.Width;
      auto innerBottom = outerBottom - bottom.Width;

      // Sides of one colour are rectangles, so the corners have no seams. Otherwise the top and bottom sides
      // are rectangles and the left and right sides trapezoids mitred over their corners, so a corner blends
      // one side's colour into the other's rather than into what's behind.
      auto sides = {&top, &right, &bottom, &left};
      const FragmentBorderSide *firstPainted = nullptr;
      auto oneColour = true;
      for (const auto *side : sides)
      {
        if (!side->IsPainted)
        {
          oneColour &= side->Width == 0;
          continue;
        }
        firstPainted = firstPainted ? firstPainted : side;
        oneColour &= side->Colour == firstPainted->Colour;
      }
      if (!firstPainted)
      {
        return;
      }
      if (oneColour)
      {
        auto colour = firstPainted->Colour;
        context.FillRect({outerLeft, outerTop, outerRight - outerLeft, top.Width}, colour);
        context.FillRect({outerLeft, innerBottom, outerRight - outerLeft, bottom.Width}, colour);
        context.FillRect({outerLeft, innerTop, left.Width, innerBottom - innerTop}, colour);
        context.FillRect({innerRight, innerTop, right.Width, innerBottom - innerTop}, colour);
        return;
      }
      auto paintSide = [&](const FragmentBorderSide &side, PointF a, PointF b, PointF c, PointF d)
      {
        if (!side.IsPainted)
        {
          return;
        }
        Path path;
        path.MoveTo(a);
        path.AddLineTo(b);
        path.AddLineTo(c);
        path.AddLineTo(d);
        path.CloseSubpath();
        context.SetFillColor(side.Colour);
        context.FillPath(path);
      };
      paintSide(top, {outerLeft, outerTop}, {outerRight, outerTop}, {outerRight, innerTop},
                {outerLeft, innerTop});
      paintSide(bottom, {outerRight, outerBottom}, {outerLeft, outerBottom}, {outerLeft, innerBottom},
                {outerRight, innerBottom});
      paintSide(right, {outerRight, outerTop}, {outerRight, outerBottom}, {innerRight, innerBottom},
                {innerRight, innerTop});
      paintSide(left, {outerLeft, outerBottom}, {outerLeft, outerTop}, {innerLeft, innerTop},
                {innerLeft, innerBottom});
    }

    /// @brief The image @p fragment shows: its generated image drawn into @p rect, or else its box's.
    KRYS_NODISCARD RefPtr<Image> FragmentImage(const BoxFragment &fragment, const RectF &rect) noexcept
    {
      if (auto *gradient =
            fragment.GeneratedImage ? DynamicDowncast<StyleGradientImage>(*fragment.GeneratedImage) : nullptr)
      {
        return gradient->ImageForStyle(fragment.GeneratingBox->Style(), rect.Size());
      }
      return ShareRefPtr(Downcast<layout::ElementBox>(*fragment.GeneratingBox).GetImage());
    }

    /// @brief Paints a list marker's @p fragment, whose border box is @p borderBox: a bullet as a filled
    /// circle, a circle's outline or a filled square a third of the ascent across, or else its text, as the
    /// render tree's markers paint.
    void PaintListMarker(GraphicsContext &context, const BoxFragment &fragment, const LayoutRect &borderBox,
                         float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      if (!IsFragmentVisible(style))
      {
        return;
      }
      if (const auto &marker = Downcast<layout::ElementBox>(*fragment.GeneratingBox);
          marker.IsListMarkerImage())
      {
        if (auto image = FragmentImage(fragment, RectF(borderBox));
            image && !image->IsNull() && !borderBox.IsEmpty())
        {
          (void)context.DrawImage(*image, RectF(borderBox));
        }
        return;
      }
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
      if (fragment.MarkerText.empty())
      {
        return;
      }
      auto origin = PointF(borderBox.X().ToFloat(), borderBox.Y().ToFloat() + std::round(metrics.Ascent));
      origin = RoundPointToDevicePixels(LayoutPoint(origin), deviceScaleFactor, true);
      context.SetFillColor(colour);
      (void)style.GetFontCascade().DrawText(context, TextRun {.Text = fragment.MarkerText}, origin);
    }

    /// @brief Paints what a missing image's @p fragment, whose border box is @p borderBox, shows, as the
    /// render tree's images do: a light grey outline in its content box, with the broken image icon centred
    /// in it if it failed and has no alternative text, and its alternative text at its top, each if it fits.
    void PaintMissingImage(GraphicsContext &context, const BoxFragment &fragment, const LayoutRect &borderBox,
                           float deviceScaleFactor) noexcept
    {
      // FIXME: Vertical writing modes.
      const auto &missingImage = *fragment.MissingImage;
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

    /// @brief Where a replaced box draws its image of natural size @p naturalSize in its content box
    /// @p contentBox, as its `object-fit` sizes it and its `object-position` places it.
    /// @see https://drafts.csswg.org/css-images-3/#the-object-fit
    /// @see https://drafts.csswg.org/css-images-3/#the-object-position
    KRYS_NODISCARD LayoutRect ObjectFitRect(const css::ComputedStyle &style, const LayoutRect &contentBox,
                                            const LayoutSize &naturalSize) noexcept
    {
      if (naturalSize.IsEmpty())
      {
        return contentBox;
      }
      auto rect = contentBox;
      switch (style.ObjectFit())
      {
        case css::computed::ObjectFit::Fill: break;
        case css::computed::ObjectFit::None: rect.SetSize(naturalSize); break;
        case css::computed::ObjectFit::Contain:
        case css::computed::ObjectFit::ScaleDown:
        case css::computed::ObjectFit::Cover:
        {
          auto fit = style.ObjectFit() == css::computed::ObjectFit::Cover ? AspectRatioFit::Grow
                                                                          : AspectRatioFit::Shrink;
          rect.SetSize(FitToAspectRatio(rect.Size(), naturalSize, fit));
          // Scaled down, it's never larger than its natural size.
          if (style.ObjectFit() == css::computed::ObjectFit::ScaleDown && rect.Width() > naturalSize.Width())
          {
            rect.SetSize(naturalSize);
          }
          break;
        }
      }
      const auto &position = style.ObjectPosition();
      rect.Move(
        css::ToUsed<LayoutUnit>(position.X, contentBox.Width() - rect.Width(), style.UsedZoomForLength()),
        css::ToUsed<LayoutUnit>(position.Y, contentBox.Height() - rect.Height(), style.UsedZoomForLength()));
      return rect;
    }

    /// @brief Paints the image a replaced box's @p fragment shows, whose border box is @p borderBox, where
    /// its `object-fit` and `object-position` put it, clipped to its content box, in its `image-orientation`
    /// and with the interpolation its `image-rendering` asks for.
    void PaintReplacedContent(GraphicsContext &context, const BoxFragment &fragment,
                              const LayoutRect &borderBox, float deviceScaleFactor) noexcept
    {
      if (fragment.MissingImage)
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
      // A generated image has no natural size, and fills its content box.
      auto naturalSize = fragment.GeneratedImage || !box.HasIntrinsicWidth() || !box.HasIntrinsicHeight()
                           ? LayoutSize {}
                           : LayoutSize(box.IntrinsicWidth(), box.IntrinsicHeight());
      auto imageRect = ObjectFitRect(style, contentBox, naturalSize);
      auto rect = SnapRectToDevicePixels(imageRect, deviceScaleFactor);
      auto image = FragmentImage(fragment, rect);
      if (!image || image->IsNull() || !IsFragmentVisible(style) || contentBox.IsEmpty() || rect.Width() <= 0
          || rect.Height() <= 0)
      {
        return;
      }
      auto clips = !contentBox.Contains(imageRect);
      GraphicsContextStateSaver stateSaver(context, clips);
      if (clips)
      {
        context.Clip(RectF(contentBox));
      }
      auto quality = image->IsBitmapImage()
                       ? ImageQualityController::InterpolationQualityFromStyle(style).value_or(
                           InterpolationQuality::Default)
                       : InterpolationQuality::Default;
      (void)context.DrawImage(
        *image, rect,
        {css::ToPlatform<css::computed::ImageOrientation> {}(style.ImageOrientation()), quality});
    }

    /// @brief Paints the background and borders of @p fragment, whose border box is @p borderBox.
    void PaintBoxDecorations(GraphicsContext &context, const BoxFragment &fragment,
                             const LayoutRect &borderBox, const layout::Box *canvasBackgroundBox,
                             float deviceScaleFactor) noexcept
    {
      // Backgrounds and borders are snapped to device pixels, as the render tree's painters snap them.
      auto decorationRect = borderBox;
      if (fragment.DecorationRect)
      {
        decorationRect = *fragment.DecorationRect;
        decorationRect.MoveBy(borderBox.Location());
      }
      auto rect = SnapRectToDevicePixels(decorationRect, deviceScaleFactor);
      const auto &style = fragment.GeneratingBox->Style();
      // The canvas paints the root's background whatever its visibility.
      if (!IsFragmentVisible(style))
      {
        return;
      }
      // A table cell paints its column group's, column's, row group's and row's backgrounds under its own.
      // FIXME: Background images, positioned in the box they're from.
      for (const auto &box : fragment.BackgroundBoxes)
      {
        if (auto colour = FragmentBackgroundColour(box->Style()); colour.IsVisible())
        {
          context.FillRect(rect, colour);
        }
      }
      // The canvas paints the background propagated to it.
      if (auto colour = FragmentBackgroundColour(style);
          fragment.PaintsOwnBackground && fragment.GeneratingBox.get() != canvasBackgroundBox
          && colour.IsVisible())
      {
        context.FillRect(rect, colour);
      }
      if (fragment.PaintsOwnBorders)
      {
        PaintFragmentBorders(context, style, rect);
      }
    }

    /// @brief Paints the collapsed borders of the table whose fragment is @p fragment, at @p offset.
    void PaintCollapsedBorderLines(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                                   float deviceScaleFactor) noexcept
    {
      for (const auto &line : fragment.CollapsedBorders)
      {
        // FIXME: Paint the other border styles.
        if (line.Style != css::computed::BorderStyle::Solid || !line.Colour.IsVisible())
        {
          continue;
        }
        auto rect = line.Rect;
        rect.MoveBy(offset);
        context.FillRect(SnapRectToDevicePixels(rect, deviceScaleFactor), line.Colour);
      }
    }

    KRYS_NODISCARD bool IsPositionedFragment(const BoxFragment &fragment) noexcept
    {
      return fragment.GeneratingBox->IsPositioned();
    }

    KRYS_NODISCARD bool IsFloatFragment(const BoxFragment &fragment) noexcept
    {
      return fragment.GeneratingBox->IsFloatingPositioned() && !IsPositionedFragment(fragment);
    }

    /// @brief Whether @p fragment is an atomic inline-level box's, which paints with its line.
    KRYS_NODISCARD bool IsAtomicInlineFragment(const BoxFragment &fragment) noexcept
    {
      return fragment.GeneratingBox->IsAtomicInlineBox() && !IsPositionedFragment(fragment);
    }

    /// @brief Whether @p fragment is painted on its own, rather than with the block flow it's in: a float, a
    /// positioned box, or an atomic inline-level box.
    KRYS_NODISCARD bool IsPaintedSeparately(const BoxFragment &fragment) noexcept
    {
      return IsFloatFragment(fragment) || IsPositionedFragment(fragment) || IsAtomicInlineFragment(fragment);
    }

    void PaintBlockContents(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                            const layout::Box *canvasBackgroundBox, float deviceScaleFactor) noexcept;

    /// @brief Paints the background and borders of each in-flow block box under @p fragment, which is at
    /// @p offset, in tree order.
    void PaintBlockDecorations(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                               const layout::Box *canvasBackgroundBox, float deviceScaleFactor) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        if (IsPaintedSeparately(child))
        {
          continue;
        }
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        PaintBoxDecorations(context, child, borderBox, canvasBackgroundBox, deviceScaleFactor);
        PaintBlockDecorations(context, child, borderBox.Location(), canvasBackgroundBox, deviceScaleFactor);
        PaintCollapsedBorderLines(context, child, borderBox.Location(), deviceScaleFactor);
      }
    }

    void PaintFragmentText(GraphicsContext &context, const layout::InlineFragment &item,
                           const RectF &rect) noexcept
    {
      const auto &style = item.GeneratingBox->Style();
      auto colour = style.ColorResolvingCurrentColor(css::PropertyId::Color);
      if (!colour.IsVisible() || item.RenderedText.empty() || !IsFragmentVisible(style))
      {
        return;
      }
      const auto &textBox = static_cast<const layout::InlineTextBox &>(*item.GeneratingBox);
      auto run = TextRun {.Text = item.RenderedText,
                          .Direction = item.Direction,
                          .XPos = item.TextLogicalLeft,
                          .Expansion = item.Expansion,
                          .ExpansionBehavior = item.ExpansionBehavior,
                          .TabSize = css::UsedTabSize(
                            style.TabSize(), css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
                            style.UsedZoomForLength()),
                          .CharacterScanForCodePath = !textBox.CanUseSimpleFontCodePath()};
      // The baseline is the font's ascent below the top, rounded as the render tree's text painter does.
      auto origin = PointF(rect.X(), rect.Y() + std::round(style.MetricsOfPrimaryFont().Ascent));
      context.SetFillColor(colour);
      (void)style.GetFontCascade().DrawText(context, run, origin);
    }

    /// @brief Paints the inline content of @p fragment, which is at @p offset, and of each block box under
    /// it, in tree order: a replaced box's image, and on each line, its inline boxes' backgrounds and borders
    /// and its text, in order.
    void PaintInlineContent(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                            const layout::Box *canvasBackgroundBox, float deviceScaleFactor) noexcept
    {
      // A replaced box's content, and a list marker, paint with the inline content.
      if (fragment.GeneratingBox->IsListMarkerBox())
      {
        PaintListMarker(context, fragment, LayoutRect(offset, fragment.BorderBoxRect.Size()),
                        deviceScaleFactor);
      }
      else if (fragment.GeneratingBox->IsReplacedBox())
      {
        PaintReplacedContent(context, fragment, LayoutRect(offset, fragment.BorderBoxRect.Size()),
                             deviceScaleFactor);
      }
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          auto itemRect = item.Rect;
          itemRect.MoveBy(offset);
          if (Is<layout::InlineTextBox>(*item.GeneratingBox))
          {
            // From its exact position, as the render tree paints text from its display boxes.
            PaintFragmentText(context, item,
                              RectF(offset.X().ToFloat() + item.TextLeft, offset.Y().ToFloat() + item.TextTop,
                                    itemRect.Width().ToFloat(), itemRect.Height().ToFloat()));
            continue;
          }
          if (item.GeneratingBox->IsAtomicInlineBox())
          {
            // Painted whole, as if it established a stacking context.
            auto it = std::ranges::find_if(fragment.Children, [&](const BoxFragment &child)
                                           { return child.GeneratingBox.get() == item.GeneratingBox.get(); });
            if (it != fragment.Children.end() && !IsPositionedFragment(*it))
            {
              auto borderBox = it->BorderBoxRect;
              borderBox.MoveBy(offset);
              PaintBoxDecorations(context, *it, borderBox, canvasBackgroundBox, deviceScaleFactor);
              PaintBlockContents(context, *it, borderBox.Location(), canvasBackgroundBox, deviceScaleFactor);
            }
            continue;
          }
          auto rect = SnapRectToDevicePixels(itemRect, deviceScaleFactor);
          const auto &style = item.GeneratingBox->Style();
          if (!IsFragmentVisible(style))
          {
            continue;
          }
          if (auto colour = FragmentBackgroundColour(style); colour.IsVisible())
          {
            context.FillRect(rect, colour);
          }
          PaintFragmentBorders(context, style, rect, item.IsFirstForBox, item.IsLastForBox);
        }
      }
      for (const auto &child : fragment.Children)
      {
        if (IsPaintedSeparately(child))
        {
          continue;
        }
        auto childOffset = offset;
        childOffset.MoveBy(child.BorderBoxRect.Location());
        PaintInlineContent(context, child, childOffset, canvasBackgroundBox, deviceScaleFactor);
      }
    }

    void PaintFloats(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                     const layout::Box *canvasBackgroundBox, float deviceScaleFactor) noexcept;

    /// @brief Paints what's under @p fragment, which is at @p offset: the in-flow block boxes' backgrounds
    /// and borders, then the floats, then the inline content.
    void PaintBlockContents(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                            const layout::Box *canvasBackgroundBox, float deviceScaleFactor) noexcept
    {
      PaintBlockDecorations(context, fragment, offset, canvasBackgroundBox, deviceScaleFactor);
      PaintFloats(context, fragment, offset, canvasBackgroundBox, deviceScaleFactor);
      PaintInlineContent(context, fragment, offset, canvasBackgroundBox, deviceScaleFactor);
    }

    /// @brief Paints each float under @p fragment, which is at @p offset, in tree order, each as a whole: its
    /// background and borders, then its contents.
    /// @see https://www.w3.org/TR/CSS2/zindex.html#painting-order
    void PaintFloats(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                     const layout::Box *canvasBackgroundBox, float deviceScaleFactor) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        if (IsPositionedFragment(child) || IsAtomicInlineFragment(child))
        {
          continue;
        }
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        if (!IsFloatFragment(child))
        {
          PaintFloats(context, child, borderBox.Location(), canvasBackgroundBox, deviceScaleFactor);
          continue;
        }
        PaintBoxDecorations(context, child, borderBox, canvasBackgroundBox, deviceScaleFactor);
        PaintBlockContents(context, child, borderBox.Location(), canvasBackgroundBox, deviceScaleFactor);
      }
    }

    /// @brief A positioned box painted in a stacking context, at @p BorderBox.
    struct PositionedFragment
    {
      const BoxFragment *Fragment;
      LayoutRect BorderBox;
      int32 ZIndex;
    };

    /// @brief Collects the positioned boxes under @p fragment, which is at @p offset, in tree order: those in
    /// a positioned box whose z-index is auto too, as it doesn't establish a stacking context, and not those
    /// in one that does.
    void CollectPositionedFragments(const BoxFragment &fragment, LayoutPoint offset,
                                    List<PositionedFragment> &positioned) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        if (IsPositionedFragment(child))
        {
          auto zIndex = child.GeneratingBox->Style().UsedZIndex().TryValue();
          positioned.push_back({&child, borderBox, zIndex ? static_cast<int32>(zIndex->Value) : 0});
          if (zIndex)
          {
            continue;
          }
        }
        CollectPositionedFragments(child, borderBox.Location(), positioned);
      }
    }

    void PaintStackingContext(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                              const layout::Box *canvasBackgroundBox, float deviceScaleFactor) noexcept;

    void PaintPositionedFragment(GraphicsContext &context, const PositionedFragment &positioned,
                                 const layout::Box *canvasBackgroundBox, float deviceScaleFactor) noexcept
    {
      const auto &fragment = *positioned.Fragment;
      PaintBoxDecorations(context, fragment, positioned.BorderBox, canvasBackgroundBox, deviceScaleFactor);
      if (fragment.GeneratingBox->Style().UsedZIndex().IsAuto())
      {
        // Painted as if it established a stacking context, with the positioned boxes in it left to the one
        // it's in.
        PaintBlockContents(context, fragment, positioned.BorderBox.Location(), canvasBackgroundBox,
                           deviceScaleFactor);
        return;
      }
      PaintStackingContext(context, fragment, positioned.BorderBox.Location(), canvasBackgroundBox,
                           deviceScaleFactor);
    }

    /// @brief Paints what's under @p fragment, which is at @p offset, as a stacking context: the positioned
    /// boxes with negative z-indices, then the block flow, then the other positioned boxes, from the lowest
    /// z-index up, and in tree order for the same z-index.
    /// @see https://www.w3.org/TR/CSS2/zindex.html#painting-order
    void PaintStackingContext(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                              const layout::Box *canvasBackgroundBox, float deviceScaleFactor) noexcept
    {
      // FIXME: Opacity, transforms and the other properties that establish stacking contexts, and
      // relatively positioned inline boxes, which paint with their lines.
      List<PositionedFragment> positioned;
      CollectPositionedFragments(fragment, offset, positioned);
      std::ranges::stable_sort(positioned, {}, &PositionedFragment::ZIndex);
      auto firstNonNegative =
        std::ranges::find_if(positioned, [](const auto &item) { return item.ZIndex >= 0; });
      for (auto it = positioned.begin(); it != firstNonNegative; ++it)
      {
        PaintPositionedFragment(context, *it, canvasBackgroundBox, deviceScaleFactor);
      }
      PaintBlockContents(context, fragment, offset, canvasBackgroundBox, deviceScaleFactor);
      for (auto it = firstNonNegative; it != positioned.end(); ++it)
      {
        PaintPositionedFragment(context, *it, canvasBackgroundBox, deviceScaleFactor);
      }
    }
  }

  void PaintFragmentTree(const layout::BoxFragment &root, GraphicsContext &context,
                         float deviceScaleFactor) noexcept
  {
    auto *canvasBackgroundBox = CanvasBackgroundBox(root);
    if (canvasBackgroundBox)
    {
      if (auto colour = FragmentBackgroundColour(canvasBackgroundBox->Style()); colour.IsVisible())
      {
        context.FillRect(RectF(root.BorderBoxRect), colour);
      }
    }
    // FIXME: The root element's stacking context paints its background under its negative z-indices.
    PaintStackingContext(context, root, {}, canvasBackgroundBox, deviceScaleFactor);
  }
}
