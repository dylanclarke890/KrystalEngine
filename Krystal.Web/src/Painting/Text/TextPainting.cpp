#include "Krystal.Web/Painting/Text/TextPainting.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/BoxLayout/Inline/CombinedText.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/FillStroke/Used/Stroke.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/TextDecoration/Used/TextDecorationLine.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/Editing/CompositionUnderline.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/Painting/Text/InlineTextBoxStyle.hpp"
#include "Krystal.Web/Painting/Text/SelectionPainting.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Painting/Text/TextDecorationPainter.hpp"
#include "Krystal.Web/Painting/Text/TextPainter.hpp"
#include "Krystal.Web/Painting/Text/TextPaintStyle.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>

namespace krys::web::painting
{
  namespace
  {
    /// @brief What's behind text being composed that has no underlines.
    constexpr auto CompositionFillColour = SRGBA<uint8> {225, 221, 85};

    /// @brief Where vertical text at @p rect, in writing mode @p writingMode, is painted in a space turned a
    /// quarter (clockwise unless its line's over side is the left), and the transform turning it there, as
    /// the render tree's text box painter does.
    struct FragmentTurnedText
    {
      RectF PaintRect;
      AffineTransform Rotation;
    };

    KRYS_NODISCARD FragmentTurnedText TurnFragmentText(WritingMode writingMode, const RectF &rect,
                                                       float deviceScaleFactor) noexcept
    {
      auto origin = PointF(rect.X(), rect.Y() - rect.Width());
      if (writingMode.IsLineOverLeft())
      {
        origin.Move(rect.Width(), rect.Height());
      }
      origin.SetX(RoundToDevicePixel(LayoutUnit(origin.X()), deviceScaleFactor));
      auto paintRect = RectF(origin, SizeF(rect.Height(), rect.Width()));
      return {paintRect,
              Rotation(paintRect, writingMode.IsLineOverLeft() ? RotationDirection::Counterclockwise
                                                               : RotationDirection::Clockwise)};
    }
  }

  bool IsInInlineBox(const layout::Box &box, const layout::Box &inlineBox) noexcept
  {
    for (const auto *ancestor = &box; !Is<layout::InitialContainingBlock>(*ancestor);
         ancestor = &ancestor->Parent())
    {
      if (ancestor == &inlineBox)
      {
        return true;
      }
    }
    return false;
  }

  namespace
  {
    /// @brief One of the line decorations of a text fragment.
    struct FragmentTextDecoration
    {
      /// @brief The box it's placed by: an inline box, or the block container of the line for the line's root
      /// inline box.
      const layout::Box *DecoratingBox;

      css::computed::TextDecorationLine Lines;
      Colour LineColour;
      css::computed::TextDecorationStyle Style;

      /// @brief Its thickness by the font of the box it's placed by.
      float Thickness;
    };

    /// @brief The line decorations of @p textBox, a text box on a line of @p container, the outermost's
    /// first: each with the colour, style and thickness that the box it's from gives it. Those of blocks
    /// around the line are its root inline box's.
    /// @see https://drafts.csswg.org/css-text-decor-4/#line-decoration
    KRYS_NODISCARD List<FragmentTextDecoration>
      FragmentTextDecorations(const layout::BoxTree &tree, const layout::Box &textBox,
                              const layout::Box &container, bool isOnFirstLine, bool forceBlack) noexcept
    {
      List<FragmentTextDecoration> decorations;
      auto isInline = true;
      for (const auto *box = static_cast<const layout::Box *>(&textBox.Parent());
           !Is<layout::InitialContainingBlock>(*box); box = &box->Parent())
      {
        isInline = isInline && box != &container;
        const auto &decorating = isInline ? *box : container;
        const auto &fontStyle = isOnFirstLine ? decorating.FirstLineStyle() : decorating.Style();
        auto add = [&](const css::ComputedStyle &style)
        {
          if (!style.TextDecorationLine().IsNone())
          {
            decorations.push_back({.DecoratingBox = &decorating,
                                   .Lines = style.TextDecorationLine(),
                                   .LineColour = forceBlack ? Colour(Colour::black)
                                                            : TextDecorationPainter::DecorationColor(style),
                                   .Style = style.TextDecorationStyle(),
                                   .Thickness = style.TextDecorationThickness().Resolve(fontStyle)});
          }
        };
        if (isInline)
        {
          add(fontStyle);
        }
        else
        {
          if (isOnFirstLine && box->Style().HasPseudoStyle(css::PseudoElementType::FirstLine))
          {
            // Its `::first-line` is in it, and decorates the line as well.
            add(box->FirstLineStyle());
          }
          add(box->Style());
        }
        if (box->Style().Display() == css::computed::Display::RubyAnnotation
            || !css::used::InheritsTextDecorationLines(box->Style(), tree.GeneratingElement(*box)))
        {
          break;
        }
      }
      std::ranges::reverse(decorations);
      return decorations;
    }
  }

  Maybe<bool> FragmentEmphasisMarkIsAbove(const css::ComputedStyle &style) noexcept
  {
    if (style.TextEmphasisStyle().IsNone())
    {
      return {};
    }
    auto position = style.TextEmphasisPosition();
    if (style.GetWritingMode().IsVerticalTypographic())
    {
      return !position.Contains(css::computed::TextEmphasisPositionValue::Left);
    }
    return !position.Contains(css::computed::TextEmphasisPositionValue::Under);
  }

  namespace
  {
    /// @brief How a text box with @p style is painted: its fill and stroke, and its emphasis marks' colour.
    KRYS_NODISCARD TextPaintStyle FragmentTextPaintStyle(const css::ComputedStyle &style,
                                                         const FragmentPaintScope &scope) noexcept
    {
      auto paintStyle = TextPaintStyle {};
      auto viewport = SizeI(scope.Viewport.Width().ToInt(), scope.Viewport.Height().ToInt());
      paintStyle.StrokeWidth = css::used::StrokeWidth(style, viewport);
      paintStyle.PaintOrder = style.PaintOrder();
      paintStyle.Join = css::ConvertToPlatform(style.StrokeLinejoin());
      paintStyle.Cap = css::ConvertToPlatform(style.StrokeLinecap());
      paintStyle.MiterLimit = style.StrokeMiterLimit().Value.Value;
      paintStyle.FillColor = style.ColorResolvingCurrentColor(css::PropertyId::Color);
      paintStyle.StrokeColor = css::used::StrokeColor(style);
      paintStyle.EmphasisMarkColor = style.ColorResolvingCurrentColor(css::PropertyId::TextEmphasisColor);
      if (scope.ForceBlackText)
      {
        paintStyle.FillColor = Colour::black;
        paintStyle.StrokeColor = Colour::black;
        paintStyle.EmphasisMarkColor = Colour::black;
      }
      return paintStyle;
    }

    /// @brief The top of the content box of @p box, an inline box on @p line, or of the line's root inline
    /// box if it's @p container, the block container whose content box is @p containerWidth wide; nothing if
    /// it isn't on the line.
    KRYS_NODISCARD Maybe<float> FragmentDecoratingBoxContentTop(const layout::Box &box,
                                                                const layout::Box &container,
                                                                const layout::LineFragment &line,
                                                                LayoutUnit containerWidth) noexcept
    {
      if (&box == &container)
      {
        return line.RootInlineBoxRect.Y().ToFloat();
      }
      auto it = std::ranges::find_if(line.Items, [&](const layout::InlineFragment &item)
                                     { return item.GeneratingBox.get() == &box; });
      if (it == line.Items.end())
      {
        return {};
      }
      const auto &style = box.Style();
      auto zoom = style.UsedZoomForLength();
      return (it->Rect.Y() + css::ToUsed<LayoutUnit>(style.BorderTopWidth(), zoom)
              + css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingTop(), containerWidth, zoom))
        .ToFloat();
    }

    /// @brief The height of the content box of @p box, whose top is @p top, on @p line (its root inline box's
    /// if it's @p container), and how far below it the lowest underlined content in it on the line reaches,
    /// for underlines aligned as for `under`.
    KRYS_NODISCARD Pair<float, float> FragmentUnderlinedExtent(const layout::Box &box,
                                                               const layout::Box &container,
                                                               const layout::LineFragment &line,
                                                               LayoutUnit containerWidth, float top) noexcept
    {
      auto borderBox = line.RootInlineBoxRect;
      auto bottomEdge = 0_lu;
      auto isRoot = &box == &container;
      if (!isRoot)
      {
        borderBox = std::ranges::find_if(line.Items, [&](const layout::InlineFragment &item)
                                         { return item.GeneratingBox.get() == &box; })
                      ->Rect;
        const auto &style = box.Style();
        auto zoom = style.UsedZoomForLength();
        bottomEdge = css::ToUsed<LayoutUnit>(style.BorderBottomWidth(), zoom)
                     + css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingBottom(), containerWidth, zoom);
      }
      auto bottom = borderBox.MaxY().ToFloat();
      for (const auto &item : line.Items)
      {
        const auto &itemBox = *item.GeneratingBox;
        if ((itemBox.IsInlineBox() && !Is<layout::InlineTextBox>(itemBox)) || itemBox.IsOutOfFlowPositioned()
            || !item.Style().TextDecorationLineInEffect().HasUnderline()
            || (!isRoot && !IsInInlineBox(itemBox, box)))
        {
          continue;
        }
        if (Is<layout::InlineTextBox>(itemBox)
            || item.Style().TextDecorationSkipInk() == css::computed::TextDecorationSkipInk::None)
        {
          bottom = std::max(bottom, item.Rect.MaxY().ToFloat());
        }
      }
      return {(borderBox.MaxY() - bottomEdge).ToFloat() - top, bottom - borderBox.MaxY().ToFloat()};
    }
  }

  Pair<LayoutUnit, LayoutUnit> FragmentLineHighlightExtent(const layout::BoxFragment &fragment,
                                                           const layout::LineFragment &line) noexcept
  {
    auto top = line.ContentTop;
    auto bottom = line.ContentBottom;
    auto index = static_cast<size_t>(&line - fragment.Lines.data());
    const layout::LineFragment *neighbour = nullptr;
    if (fragment.GeneratingBox->Style().GetWritingMode().IsLineInverted())
    {
      neighbour = index + 1 < fragment.Lines.size() && !fragment.Lines[index + 1].IsFirstAfterColumnBreak
                    ? &fragment.Lines[index + 1]
                    : nullptr;
    }
    else
    {
      neighbour = index && !line.IsFirstAfterColumnBreak ? &fragment.Lines[index - 1] : nullptr;
    }
    if (neighbour && neighbour->ContentTop < line.ContentTop)
    {
      top = neighbour->ContentBottom;
    }
    else if (neighbour)
    {
      bottom = neighbour->ContentTop;
    }
    return {top, bottom};
  }

  namespace
  {
    /// @brief Paints @p item, a text fragment on @p line of @p fragment, at @p rect, in a space where its
    /// line runs from left to right: its text with its shadows, strokes and emphasis marks, the underlines
    /// and overlines of its decorating boxes under it and its line-through over it, as the render tree's text
    /// box painter does; custom highlights' backgrounds behind it, from the top to the bottom of
    /// @p highlightBand, and it in their styles.
    /// @see https://drafts.csswg.org/css-text-decor-4/
    void PaintLineOrientedFragmentText(GraphicsContext &context, const layout::BoxFragment &fragment,
                                       const layout::LineFragment &line, const layout::InlineFragment &item,
                                       const RectF &rect, const RectF &highlightBand,
                                       const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      const auto &style = item.Style();
      if (item.RenderedText().empty() || !IsFragmentVisible(style))
      {
        return;
      }
      const auto &textBox = static_cast<const layout::InlineTextBox &>(*item.GeneratingBox);
      // Text combined upright is drawn whole, in the font and compression that fit it in its em.
      auto isCombined = textBox.IsCombined();
      auto run = item.Run();
      // Cut short by `text-overflow`, only its start shows, or its end if it runs the other way from its
      // line.
      auto paintedLength =
        static_cast<uint32>(std::min<size_t>(run.Length(), item.VisibleTextLength.value_or(run.Length())));
      auto paintedStart = item.VisibleTextIsAtEnd ? static_cast<uint32>(run.Length()) - paintedLength : 0u;
      const auto &font = style.GetFontCascade();
      // It's shaped with what's next to it in other inline boxes, of which only its own is drawn.
      auto shapedRun = item.ShapedRun();
      auto shapedStart = item.Shaped ? item.Shaped->Start : 0u;
      auto shapedLeft = item.Shaped ? item.Shaped->Left : 0.f;
      auto adjustToRange = [&](LayoutRect &rangeRect, uint32 start, uint32 end)
      {
        rangeRect.Move(LayoutUnit(shapedLeft), 0_lu);
        font.AdjustSelectionRectForText(shapedRun, rangeRect, shapedStart + start, shapedStart + end);
      };
      auto basePaintStyle = FragmentTextPaintStyle(style, scope);
      auto noShadow = css::computed::TextShadow {css::keywords::None {}};
      const auto &baseShadow = scope.ForceBlackText ? noShadow : style.TextShadow();

      // The baseline is the font's ascent below the top, rounded as the render tree's text painter does:
      // along the block axis, or turned, along the line.
      auto textOriginFor = [&](const RectF &box)
      {
        auto ascent = std::round(style.MetricsOfPrimaryFont().Ascent);
        if (style.GetWritingMode().IsVertical())
        {
          return PointF(RoundToDevicePixel(LayoutUnit(box.X()), deviceScaleFactor), box.Y() + ascent);
        }
        return PointF(box.X(), RoundToDevicePixel(LayoutUnit(box.Y() + ascent), deviceScaleFactor));
      };

      // The decorations its decorating boxes give it: the root inline box (its block container's, or the
      // nearest element's above an anonymous one) and the inline boxes it's in.
      const auto &container = *fragment.GeneratingBox;
      // On the first formatted line, each box decorates it with its first-line style (`::first-line`).
      auto styleOf = [&](const layout::Box &box) -> const css::ComputedStyle &
      {
        return item.IsOnFirstLine ? box.FirstLineStyle() : box.Style();
      };
      const auto textDecorations =
        FragmentTextDecorations(*scope.Tree, textBox, container, item.IsOnFirstLine, scope.ForceBlackText);
      // Custom highlights, which a text clip leaves out.
      auto highlights = scope.ForceBlackText
                          ? FragmentHighlights {}
                          : CollectFragmentHighlights(*scope.Tree, item, static_cast<uint32>(run.Length()),
                                                      paintedStart, paintedStart + paintedLength);
      // The selection, which a text clip leaves out too.
      // Text being composed with an input method shows its clauses' underlines in place of the selection, or
      // without any, a fill behind it.
      const auto &editor = scope.Tree->GetDocument().GetEditor();
      auto isComposed = !scope.ForceBlackText && editor.CompositionNode()
                        && FragmentTextNode(*scope.Tree, textBox) == editor.CompositionNode();
      auto hasClauses = isComposed && editor.CompositionUsesCustomUnderlines();
      auto offsetInText = [&](uint32 offset)
      {
        return FragmentTextOffset(*scope.Tree, item, offset, static_cast<uint32>(run.Length()), paintedStart,
                                  paintedStart + paintedLength);
      };
      auto selection = scope.ForceBlackText || hasClauses
                         ? Maybe<FragmentSelection> {}
                         : CollectFragmentSelection(item, static_cast<uint32>(run.Length()), paintedStart,
                                                    paintedStart + paintedLength, scope);
      if (scope.PaintsSelectionOnly() && !selection)
      {
        return;
      }
      auto hasDecoration = !textDecorations.empty() || highlights.HasDecoration;
      const auto &parentBox = textBox.Parent();
      const auto *parent =
        parentBox.IsInlineBox() ? &static_cast<const layout::Box &>(parentBox) : &container;
      const auto &parentStyle = styleOf(*parent);

      // A range of it, in its own style.
      auto paintMarkedText = [&](const StyledMarkedText &markedText)
      {
        auto rangeStart = markedText.StartOffset;
        auto rangeEnd = markedText.EndOffset;
        const auto &paintStyle = markedText.MarkedStyle.TextStyles;
        const auto &shadow = markedText.MarkedStyle.TextShadow;
        // Decorations span the range.
        auto decoratedRect = LayoutRect(rect);
        if (rangeStart || rangeEnd != run.Length())
        {
          adjustToRange(decoratedRect, rangeStart, rangeEnd);
        }
        auto snapped =
          SnapRectToDevicePixelsWithWritingDirection(decoratedRect, deviceScaleFactor, run.Ltr());
        // They go on through the word spacing before it.
        auto linesRect = snapped;
        if (!rangeStart && item.LeadingWordSpacing > 0)
        {
          linesRect.Expand(item.LeadingWordSpacing, 0);
          linesRect.Move(-item.LeadingWordSpacing, 0);
        }
        TextDecorationPainter decorationPainter {context, font, shadow, false, style.GetWritingMode()};
        auto decorations = textDecorations;
        // Highlights' own go over those of what they're on.
        for (const auto &highlight : highlights.Texts)
        {
          if (highlight.StartOffset > rangeStart || highlight.EndOffset < rangeEnd)
          {
            continue;
          }
          if (const auto *pseudoStyle = highlights.StyleOf(highlight.HighlightName);
              pseudoStyle && !pseudoStyle->TextDecorationLine().IsNone())
          {
            decorations.push_back({.DecoratingBox = parent,
                                   .Lines = pseudoStyle->TextDecorationLine(),
                                   .LineColour = TextDecorationPainter::DecorationColor(*pseudoStyle),
                                   .Style = pseudoStyle->TextDecorationStyle(),
                                   .Thickness = pseudoStyle->TextDecorationThickness().Resolve(parentStyle)});
          }
        }
        // One of a decoration's lines alone.
        using LineFlag = css::computed::TextDecorationLine::Flag;
        auto stylesOf = [](const FragmentTextDecoration &decoration, LineFlag flag)
        {
          auto styles = TextDecorationPainter::Styles {};
          auto &lineStyle = flag == LineFlag::Underline  ? styles.Underline
                            : flag == LineFlag::Overline ? styles.Overline
                                                         : styles.Linethrough;
          lineStyle = {decoration.LineColour, decoration.Style};
          return styles;
        };
        auto autoThicknessOf = [&](const css::ComputedStyle &boxStyle)
        {
          return CeilToDevicePixel(
            css::computed::TextDecorationThickness {css::keywords::Auto {}}.Resolve(boxStyle),
            deviceScaleFactor);
        };
        // Unlike the other lines, a line-through is where the text's own font has it.
        auto lineThroughCentreFor = [&](float thickness)
        {
          return 2 * parentStyle.MetricsOfPrimaryFont().Ascent / 3 + autoThicknessOf(parentStyle) / 2
                 - thickness / 2;
        };
        if (!decorations.empty())
        {
          UpdateGraphicsContext(context, paintStyle);
          auto containerWidth = fragment.ContentBoxRect.Width();
          auto parentTop = FragmentDecoratingBoxContentTop(*parent, container, line, containerWidth);
          // Under the text: the underlines, then the overlines, and the line-throughs' shadows.
          for (auto flag : {LineFlag::Underline, LineFlag::Overline, LineFlag::LineThrough})
          {
            for (const auto &decoration : decorations)
            {
              if (!decoration.Lines.Contains(flag))
              {
                continue;
              }
              const auto &box = *decoration.DecoratingBox;
              auto isRoot = &box == &container;
              const auto &boxStyle = styleOf(box);
              auto thickness = CeilToDevicePixel(decoration.Thickness, deviceScaleFactor);
              auto isWavy = decoration.Style == css::computed::TextDecorationStyle::Wavy;
              auto location = linesRect.Location();
              auto underlineOffset = 0.f;
              auto overlineOffset = 0.f;
              if (flag != LineFlag::LineThrough)
              {
                auto top = FragmentDecoratingBoxContentTop(box, container, line, containerWidth);
                if (&box != parent)
                {
                  if (top && parentTop)
                  {
                    location.Move(0.f, *top - *parentTop + TextBoxEdgeAdjustmentForUnderline(parentStyle));
                  }
                }
                else if (!isRoot)
                {
                  location.Move(0.f, TextBoxEdgeAdjustmentForUnderline(boxStyle));
                }
                auto [contentHeight, offsetFromBottomMost] =
                  top ? FragmentUnderlinedExtent(box, container, line, containerWidth, *top)
                      : Pair<float, float> {};
                if (flag == LineFlag::Underline)
                {
                  underlineOffset =
                    UnderlineOffsetForDecoratingBox(boxStyle, contentHeight, offsetFromBottomMost, isRoot)
                    + (isWavy ? WavyOffsetFromDecoration() : 0.f);
                }
                else
                {
                  overlineOffset = OverlineOffsetForDecoratingBox(boxStyle, contentHeight)
                                   + (autoThicknessOf(boxStyle) - thickness)
                                   - (isWavy ? WavyOffsetFromDecoration() : 0.f);
                }
              }
              decorationPainter.PaintBackgroundDecorations(
                style, shapedRun,
                {textOriginFor(item.Shaped ? rect : RectF(snapped)) + SizeF(shapedLeft, 0),
                 RoundPointToDevicePixels(LayoutPoint(location), deviceScaleFactor, run.Ltr()),
                 linesRect.Width(), thickness, underlineOffset, overlineOffset,
                 lineThroughCentreFor(thickness), std::round(boxStyle.MetricsOfPrimaryFont().Ascent) + 2.f,
                 GetWavyStrokeParameters(boxStyle.ComputedFontSize())},
                css::computed::TextDecorationLine {EnumSet<LineFlag> {flag}}, stylesOf(decoration, flag));
            }
          }
        }

        // The text, with its shadows, strokes and emphasis marks.
        {
          auto emphasisIsAbove = FragmentEmphasisMarkIsAbove(style);
          auto emphasisMark = emphasisIsAbove ? style.TextEmphasisStyle().MarkString() : StringAtom {};
          auto emphasisMarkOffset = 0.f;
          if (!emphasisMark.View().empty())
          {
            emphasisMarkOffset =
              *emphasisIsAbove
                ? -std::round(font.MetricsOfPrimaryFont().Ascent) - font.EmphasisMarkDescent(emphasisMark)
                : std::round(font.MetricsOfPrimaryFont().Descent) + font.EmphasisMarkAscent(emphasisMark);
          }
          if (isCombined)
          {
            // Upright, not turned with the line, centred in its box, as the render tree's text box painter
            // draws it.
            auto combined = CombineText(style, textBox.Content());
            auto combinedFont = FontCascade(FontCascadeDescription {combined.Description}, font);
            combinedFont.Update(ShareRefPtr(font.GetFontSelector()));
            auto combinedText = TextPainterCombinedText {combined.HorizontalScale, font};
            TextPainter textPainter {context,      combinedFont,       style,        paintStyle, shadow,
                                     emphasisMark, emphasisMarkOffset, &combinedText};
            GraphicsContextStateSaver stateSaver(context);
            context.ConcatTransform(Rotation(rect, RotationDirection::Counterclockwise));
            UpdateGraphicsContext(context, paintStyle);
            auto origin = CombinedTextOrigin(combined, rect);
            origin.SetX(RoundToDevicePixel(LayoutUnit(origin.X()), deviceScaleFactor));
            textPainter.PaintRange(run, rect, origin, rangeStart, rangeEnd);
          }
          else
          {
            TextPainter textPainter {context,           font, style, paintStyle, shadow, emphasisMark,
                                     emphasisMarkOffset};
            GraphicsContextStateSaver stateSaver(context, paintStyle.StrokeWidth > 0);
            UpdateGraphicsContext(context, paintStyle);
            textPainter.PaintRange(shapedRun, rect, textOriginFor(rect) + SizeF(shapedLeft, 0),
                                   shapedStart + rangeStart, shapedStart + rangeEnd);
          }
        }

        // Its line-throughs go over it.
        for (const auto &decoration : decorations)
        {
          if (decoration.Lines.HasLineThrough())
          {
            auto thickness = CeilToDevicePixel(decoration.Thickness, deviceScaleFactor);
            decorationPainter.PaintForegroundDecorations(
              {linesRect.Location(), linesRect.Width(), thickness, lineThroughCentreFor(thickness),
               GetWavyStrokeParameters(parentStyle.ComputedFontSize())},
              stylesOf(decoration, LineFlag::LineThrough));
          }
        }
      };

      StyledMarkedText::Style baseStyle {{}, basePaintStyle, {}, baseShadow};
      auto resolve = [&](const MarkedText &markedText, const StyledMarkedText::Style &under)
      {
        auto resolved = under;
        if (const auto *pseudoStyle = markedText.MarkedType == MarkedText::Type::Highlight
                                        ? highlights.StyleOf(markedText.HighlightName)
                                        : nullptr)
        {
          StyledMarkedText::ApplyHighlightPseudoElementStyle(resolved, *pseudoStyle, {});
        }
        if (markedText.MarkedType == MarkedText::Type::Selection)
        {
          // As the render tree's selection paint style has it.
          auto &textStyles = resolved.TextStyles;
          if (selection->ForegroundColor.IsValid())
          {
            textStyles.FillColor = selection->ForegroundColor;
          }
          if (selection->EmphasisMarkColor.IsValid())
          {
            textStyles.EmphasisMarkColor = selection->EmphasisMarkColor;
          }
          if (const auto *pseudoStyle = selection->PseudoStyle.get())
          {
            textStyles.HasExplicitlySetFillColor = pseudoStyle->HasExplicitlySetColor();
            resolved.TextShadow = pseudoStyle->TextShadow();
            textStyles.StrokeWidth = css::used::StrokeWidth(
              *pseudoStyle, SizeI(scope.Viewport.Width().ToInt(), scope.Viewport.Height().ToInt()));
            textStyles.StrokeColor = css::used::StrokeColor(*pseudoStyle);
          }
          resolved.BackgroundColor = selection->BackgroundColor;
          if (textStyles.FillColor == resolved.BackgroundColor)
          {
            resolved.BackgroundColor = resolved.BackgroundColor.InvertedColourWithAlpha(1.0);
          }
        }
        return resolved;
      };

      if (scope.PaintsSelectionOnly())
      {
        for (const auto &markedText : StyledMarkedText::SubdivideAndResolve(
               List<MarkedText> {MarkedText(selection->Text.StartOffset, selection->Text.EndOffset,
                                            MarkedText::Type::Unmarked)},
               baseStyle, resolve))
        {
          paintMarkedText(markedText);
        }
        return;
      }

      // The highlights' and the selection's backgrounds, across the line's content and out to the line
      // before it.
      auto backgroundTexts = highlights.Texts;
      if (selection)
      {
        backgroundTexts.push_back(selection->Text);
      }
      auto fillBehind = [&](uint32 start, uint32 end, const Colour &colour)
      {
        auto backgroundRect =
          LayoutRect(LayoutUnit(rect.X()), LayoutUnit(rect.Y()) - LayoutUnit(rect.Y() - highlightBand.Y()),
                     LayoutUnit(rect.Width()), LayoutUnit(std::max(0.f, highlightBand.Height())));
        adjustToRange(backgroundRect, start, end);
        context.FillRect(SnapRectToDevicePixels(backgroundRect, deviceScaleFactor), colour);
      };
      if (isComposed && !hasClauses)
      {
        auto start = offsetInText(editor.CompositionStart());
        auto end = offsetInText(editor.CompositionEnd());
        if (start < end)
        {
          fillBehind(start, end, Colour(CompositionFillColour));
        }
      }
      if (!backgroundTexts.empty())
      {
        auto backgrounds = StyledMarkedText::CoalesceAdjacentWithEqualBackground(
          StyledMarkedText::SubdivideAndResolve(backgroundTexts, baseStyle, resolve));
        for (const auto &background : backgrounds)
        {
          fillBehind(background.StartOffset, background.EndOffset, background.MarkedStyle.BackgroundColor);
        }
      }

      // The text, a range at a time in the style of what's over it.
      SmallList<MarkedText, 2> markedTexts {
        MarkedText(paintedStart, paintedStart + paintedLength, MarkedText::Type::Unmarked)};
      markedTexts.insert(markedTexts.end(), highlights.Texts.begin(), highlights.Texts.end());
      if (selection)
      {
        markedTexts.push_back(selection->Text);
      }
      auto styledMarkedTexts = StyledMarkedText::SubdivideAndResolve(markedTexts, baseStyle, resolve);
      for (const auto &markedText :
           highlights.HasDecoration ? styledMarkedTexts
           : hasDecoration ? StyledMarkedText::CoalesceAdjacentWithEqualDecorations(styledMarkedTexts)
                           : StyledMarkedText::CoalesceAdjacentWithEqualForeground(styledMarkedTexts))
      {
        paintMarkedText(markedText);
      }
      if (hasClauses)
      {
        for (const auto &underline : editor.CustomCompositionUnderlines())
        {
          auto start = offsetInText(editor.CompositionStart() + underline.StartOffset);
          auto end = offsetInText(editor.CompositionStart() + underline.EndOffset);
          if (start >= end)
          {
            continue;
          }
          auto clause = LayoutRect(rect);
          adjustToRange(clause, start, end);
          // Thick if there's room for that under the baseline.
          auto hasRoom = rect.Height() - std::round(style.MetricsOfPrimaryFont().Ascent) >= 2;
          auto thickness = underline.Thick && hasRoom ? 2.f : 1.f;
          context.SetStrokeColor(underline.UnderlineColor == CompositionUnderlineColor::TextColor
                                   ? style.ColorResolvingCurrentColor(css::PropertyId::Color)
                                   : underline.Color);
          context.SetStrokeThickness(thickness);
          // Shorter at both ends, to tell clauses next to each other apart.
          context.DrawLineForText(
            RectF(clause.X().ToFloat() + 1, rect.MaxY() - thickness, clause.Width().ToFloat() - 2, thickness),
            false);
        }
      }
    }
  }

  void PaintDecoratedFragmentText(GraphicsContext &context, const layout::BoxFragment &fragment,
                                  const layout::LineFragment &line, const layout::InlineFragment &item,
                                  const RectF &rect, const FragmentPaintScope &scope,
                                  float deviceScaleFactor) noexcept
  {
    auto writingMode = item.Style().GetWritingMode();
    // The band a highlight's background fills, along the block axis, in the space the text is painted in.
    auto [highlightTop, highlightBottom] = FragmentLineHighlightExtent(fragment, line);
    auto offset = SizeF(rect.X() - item.TextLeft, rect.Y() - item.TextTop);
    auto highlightBand = writingMode.IsHorizontal()
                           ? RectF(item.Rect.X().ToFloat(), highlightTop.ToFloat(),
                                   item.Rect.Width().ToFloat(), (highlightBottom - highlightTop).ToFloat())
                           : RectF(highlightTop.ToFloat(), item.Rect.Y().ToFloat(),
                                   (highlightBottom - highlightTop).ToFloat(), item.Rect.Height().ToFloat());
    highlightBand.Move(offset);
    if (writingMode.IsHorizontal())
    {
      PaintLineOrientedFragmentText(context, fragment, line, item, rect, highlightBand, scope,
                                    deviceScaleFactor);
      return;
    }
    // Vertical text is painted turned a quarter, its line mapped back into the turned space to run across.
    auto [paintRect, rotation] = TurnFragmentText(writingMode, rect, deviceScaleFactor);
    auto inverse = rotation.Inverse();
    if (!inverse)
    {
      return;
    }
    auto turned = [&](const LayoutRect &fragmentRect)
    {
      auto physical = RectF(fragmentRect);
      physical.Move(offset);
      return LayoutRect(inverse->MapRect(physical));
    };
    auto turnedLine = line;
    turnedLine.RootInlineBoxRect = turned(line.RootInlineBoxRect);
    for (auto &turnedItem : turnedLine.Items)
    {
      turnedItem.Rect = turned(turnedItem.Rect);
    }
    GraphicsContextStateSaver stateSaver(context);
    context.ConcatTransform(rotation);
    PaintLineOrientedFragmentText(context, fragment, turnedLine, item, paintRect,
                                  RectF(inverse->MapRect(highlightBand)), scope, deviceScaleFactor);
  }

  namespace
  {
    /// @brief Whether the selection covers the ellipsis on @p line: whether its rightmost leaf
    /// is selected text cut short where the selection covers, as the render tree's line box has it.
    KRYS_NODISCARD bool IsFragmentEllipsisSelected(const layout::LineFragment &line,
                                                   const FragmentPaintScope &scope) noexcept
    {
      if (!scope.SelectionStates)
      {
        return false;
      }
      // The items are in visual order.
      const layout::InlineFragment *rightmost = nullptr;
      for (const auto &item : line.Items)
      {
        if (IsFragmentLineLeaf(item))
        {
          rightmost = &item;
        }
      }
      if (!rightmost || !Is<layout::InlineTextBox>(*rightmost->GeneratingBox) || !rightmost->VisibleTextLength
          || FragmentItemSelectionState(*rightmost, scope) == FragmentSelectionState::None)
      {
        return false;
      }
      // Where the selection starts and ends in its text, against where it was cut short.
      const auto &item = *rightmost;
      auto boxStart = scope.Tree->TextOffset(*item.GeneratingBox);
      auto inItem = [&](uint64 offset)
      {
        auto inContent = offset > boxStart ? offset - boxStart : 0;
        return std::clamp<uint64>(inContent, item.TextStart, item.TextEnd) - item.TextStart;
      };
      // Each clamped to what shows, as the render tree clamps them to a truncated text box.
      auto length = item.TextEnd - item.TextStart;
      auto truncation = *item.VisibleTextLength;
      auto clamp = [&](uint64 offset) -> uint64
      {
        if (!truncation)
        {
          return offset;
        }
        return item.VisibleTextIsAtEnd ? std::max<uint64>(offset, length - truncation)
                                       : std::min<uint64>(offset, truncation);
      };
      const auto &states = *scope.SelectionStates;
      auto state = states.Of(*item.GeneratingBox);
      auto selectionStart =
        clamp(state == FragmentSelectionState::Start || state == FragmentSelectionState::Both
                ? inItem(states.StartOffset)
                : 0);
      auto selectionEnd = clamp(state == FragmentSelectionState::End || state == FragmentSelectionState::Both
                                  ? inItem(states.EndOffset)
                                  : length);
      return selectionStart <= truncation && selectionEnd >= truncation;
    }
  }

  void PaintFragmentEllipsis(GraphicsContext &context, const layout::BoxFragment &fragment,
                             const layout::LineFragment &line, LayoutPoint offset,
                             const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    const auto &container = *fragment.GeneratingBox;
    const auto &style = line.IsFirst ? container.FirstLineStyle() : container.Style();
    auto textColour = style.ColorResolvingCurrentColor(css::PropertyId::Color);
    auto run = TextRun {.Text = utf8_stringview(line.EllipsisText)};
    // The selection's background, across the line's highlight band, in its formatting context root's
    // selection colour (inverted where it's the text's).
    if (IsFragmentEllipsisSelected(line, scope))
    {
      if (auto background = FragmentSelectionBackgroundColour(container, scope); background.IsVisible())
      {
        if (background == textColour)
        {
          background = background.InvertedColourWithAlpha(1.0);
        }
        auto [top, bottom] = FragmentLineHighlightExtent(fragment, line);
        auto selectionRect = *line.EllipsisRect;
        if (style.GetWritingMode().IsHorizontal())
        {
          selectionRect.SetY(top);
          selectionRect.SetHeight(bottom - top);
        }
        else
        {
          selectionRect.SetX(top);
          selectionRect.SetWidth(bottom - top);
        }
        selectionRect.MoveBy(offset);
        context.FillRect(
          SnapRectToDevicePixelsWithWritingDirection(selectionRect, deviceScaleFactor, run.Ltr()),
          background);
      }
    }
    GraphicsContextStateSaver stateSaver(context);
    context.SetFillColor(textColour);
    if (const auto &shadows = style.TextShadow(); !shadows.IsNone())
    {
      const auto &zoom = style.UsedZoomForLength();
      const auto &shadow = shadows[0];
      auto blur = shadow.Blur.ResolveZoom(zoom);
      context.SetDropShadow(
        {.Offset = SizeF(LayoutSize(LayoutUnit(shadow.Location->x().ResolveZoom(zoom)),
                                    LayoutUnit(shadow.Location->y().ResolveZoom(zoom)))),
         .BlurRadius = {blur, blur},
         .Colour = style.ColorResolvingCurrentColor(shadow.Color).ToColourTypeLossy<SRGBA<uint8>>()});
    }
    auto rect = *line.EllipsisRect;
    rect.MoveBy(offset);
    // From a whole ascent, its baseline snapped along the block axis.
    auto origin = PointF(rect.Location());
    origin.Move(0.f, LayoutUnit(style.MetricsOfPrimaryFont().RoundedAscent()).ToFloat());
    if (style.GetWritingMode().IsHorizontal())
    {
      origin.SetY(RoundToDevicePixel(LayoutUnit(origin.Y()), deviceScaleFactor));
    }
    else
    {
      origin.SetX(RoundToDevicePixel(LayoutUnit(origin.X()), deviceScaleFactor));
    }
    context.DrawBidiText(style.GetFontCascade(), run, origin);
  }
}
