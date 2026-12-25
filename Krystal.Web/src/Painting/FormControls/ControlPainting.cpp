#include "Krystal.Web/Painting/FormControls/ControlPainting.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/FormControls/FileInputLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/SliderLayout.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Rendering/Painting/BackgroundPainter.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::painting
{
  void ClipToControlPaddingBox(GraphicsContext &context, const css::ComputedStyle &style,
                               const LayoutRect &borderBox, const LayoutRect &paddingBox,
                               float deviceScaleFactor) noexcept
  {
    if (css::computed::HasBorderRadius(style))
    {
      BorderShape::ShapeForBorderRect(style, borderBox).ClipToInnerShape(context, deviceScaleFactor);
    }
    context.Clip(SnapRectToDevicePixels(paddingBox, deviceScaleFactor));
  }

  RectI SliderTrackRect(const layout::BoxFragment &fragment, const LayoutRect &borderBox,
                        const FragmentPaintScope &scope) noexcept
  {
    const auto *slider = layout::SliderOf(scope.Tree->GeneratingElement(*fragment.GeneratingBox));
    if (!slider)
    {
      return {};
    }
    // It's in the slider's container.
    for (const auto &container : fragment.Children)
    {
      for (const auto &track : container.Children)
      {
        if (scope.Tree->GeneratingElement(*track.GeneratingBox) == slider->SliderTrackElement())
        {
          auto rect = track.BorderBoxRect;
          rect.MoveBy(container.BorderBoxRect.Location());
          rect.MoveBy(borderBox.Location());
          auto snapped = SnappedRectI(rect);
          snapped.MoveBy(-SnappedRectI(borderBox).Location());
          return snapped;
        }
      }
    }
    return {};
  }

  namespace
  {
    /// @brief The baseline of the first text in @p fragment, which is at @p top, if there's any.
    KRYS_NODISCARD Maybe<LayoutUnit> FirstFragmentTextBaseline(const layout::BoxFragment &fragment,
                                                               LayoutUnit top) noexcept
    {
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.TextEnd > item.TextStart)
          {
            return top + item.Rect.Y() + item.Style().MetricsOfPrimaryFont().RoundedAscent();
          }
        }
      }
      for (const auto &child : fragment.Children)
      {
        if (auto baseline = FirstFragmentTextBaseline(child, top + child.BorderBoxRect.Y()))
        {
          return baseline;
        }
      }
      return null;
    }
  }

  void PaintFileInputText(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                          const FragmentPaintScope &scope) noexcept
  {
    const auto *input = layout::FileInputOf(scope.Tree->GeneratingElement(*fragment.GeneratingBox));
    if (!input)
    {
      return;
    }
    const auto &style = fragment.GeneratingBox->Style();
    auto contentBox = fragment.ContentBoxRect;
    auto baseline = contentBox.Y() + layout::FileInputLineBaseline(style);
    auto buttonWidth = 0_lu;
    for (const auto &child : fragment.Children)
    {
      if (scope.Tree->GeneratingElement(*child.GeneratingBox) == layout::FileInputButton(*input))
      {
        buttonWidth = child.BorderBoxRect.Width() + child.Margin.Left() + child.Margin.Right();
        baseline = FirstFragmentTextBaseline(child, child.BorderBoxRect.Y()).value_or(baseline);
      }
    }
    auto textStart = layout::FileInputTextStart(buttonWidth);
    auto text = layout::FileInputText(*input, style, contentBox.Width() - textStart);
    if (text.empty())
    {
      return;
    }
    textStart +=
      css::ToUsed<LayoutUnit>(style.TextIndent().Length, contentBox.Width(), style.UsedZoomForLength());
    const auto &font = style.GetFontCascade();
    auto run = TextRun {.Text = text,
                        .Direction = style.GetWritingMode().BidiDirection(),
                        .DirectionalOverride = IsOverride(style.UnicodeBidi()),
                        .ExpansionBehavior = ExpansionBehavior::AllowRightOnly()};
    auto left = style.GetWritingMode().IsBidiLTR()
                  ? contentBox.X() + textStart
                  : contentBox.MaxX() - textStart - LayoutUnit(font.Width(run));
    GraphicsContextStateSaver stateSaver(context);
    auto border = FragmentBorderWidths(style);
    auto clipRect = LayoutRect(offset, fragment.BorderBoxRect.Size());
    clipRect.Contract({border.Left() + border.Right(), border.Top() + border.Bottom()});
    clipRect.Move(border.Left(), border.Top());
    context.Clip(EnclosingRectI(clipRect));
    context.SetFillColor(style.ColorResolvingCurrentColor(css::PropertyId::Color));
    context.DrawBidiText(font, run, PointF(RoundedPointI(offset + LayoutSize(left, baseline))));
  }
}
