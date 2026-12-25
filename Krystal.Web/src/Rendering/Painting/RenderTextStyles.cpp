/*
 * Copyright (C) 2013 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/Painting/RenderTextStyles.hpp"
#include "Krystal.Colour/ColourBlending.hpp"
#include "Krystal.Colour/ColourLuminance.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/FillStroke/Used/Stroke.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementRequest.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Ranges/SimpleRange.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAnchorElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Selection/RenderHighlight.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD Colour AdjustColorForVisibilityOnBackground(const Colour &textColor,
                                                               const Colour &backgroundColor) noexcept
    {
      if (TextColorIsLegibleAgainstBackgroundColor(textColor, backgroundColor))
      {
        return textColor;
      }

      if (RelativeLuminance(textColor) > 0.5)
      {
        return textColor.Darkened();
      }
      return textColor.Lightened();
    }

    TextPaintStyle ComputeTextSelectionPaintStyle(const TextPaintStyle &textPaintStyle,
                                                  const RenderText &renderer,
                                                  const css::ComputedStyle &lineStyle,
                                                  const PaintInfo &paintInfo,
                                                  css::computed::TextShadow &selectionShadow) noexcept
    {
      TextPaintStyle selectionPaintStyle = textPaintStyle;

      Colour foreground =
        paintInfo.ForceTextColor() ? paintInfo.ForcedTextColor() : renderer.SelectionForegroundColor();
      if (foreground.IsValid() && foreground != selectionPaintStyle.FillColor)
      {
        selectionPaintStyle.FillColor = foreground;
      }

      Colour emphasisMarkForeground =
        paintInfo.ForceTextColor() ? paintInfo.ForcedTextColor() : renderer.SelectionEmphasisMarkColor();
      if (emphasisMarkForeground.IsValid() && emphasisMarkForeground != selectionPaintStyle.EmphasisMarkColor)
      {
        selectionPaintStyle.EmphasisMarkColor = emphasisMarkForeground;
      }

      if (auto pseudoStyle = renderer.SelectionPseudoStyle())
      {
        selectionPaintStyle.HasExplicitlySetFillColor = pseudoStyle->HasExplicitlySetColor();
        selectionShadow = paintInfo.ForceTextColor() ? css::computed::TextShadow {css::keywords::None {}}
                                                     : pseudoStyle->TextShadow();
        auto viewportSize = renderer.View().FrameView().Size();
        float strokeWidth = css::used::StrokeWidth(*pseudoStyle, viewportSize);
        if (strokeWidth != selectionPaintStyle.StrokeWidth)
        {
          selectionPaintStyle.StrokeWidth = strokeWidth;
        }

        Colour stroke =
          paintInfo.ForceTextColor() ? paintInfo.ForcedTextColor() : css::used::StrokeColor(*pseudoStyle);
        if (stroke != selectionPaintStyle.StrokeColor)
        {
          selectionPaintStyle.StrokeColor = stroke;
        }
      }
      else
      {
        selectionShadow = paintInfo.ForceTextColor() ? css::computed::TextShadow {css::keywords::None {}}
                                                     : lineStyle.TextShadow();
      }
      return selectionPaintStyle;
    }

    void ComputeStyleForPseudoElementStyle(StyledMarkedText::Style &style,
                                           const css::ComputedStyle *pseudoElementStyle,
                                           const PaintInfo &paintInfo) noexcept
    {
      if (!pseudoElementStyle)
      {
        return;
      }
      StyledMarkedText::ApplyHighlightPseudoElementStyle(style, *pseudoElementStyle, paintInfo.PaintBehavior);
    }

    KRYS_NODISCARD StyledMarkedText ResolveStyleForMarkedText(const MarkedText &markedText,
                                                              const StyledMarkedText::Style &baseStyle,
                                                              const RenderText &renderer,
                                                              const css::ComputedStyle &lineStyle,
                                                              const PaintInfo &paintInfo) noexcept
    {
      auto style = baseStyle;
      switch (markedText.MarkedType)
      {
        // NOLINTNEXTLINE(bugprone-branch-clone): the grammar and spelling cases have their own note.
        // NOLINTNEXTLINE(bugprone-branch-clone): the grammar and spelling cases have their own note.
        // NOLINTNEXTLINE(bugprone-branch-clone): the grammar and spelling cases have their own note.
        case MarkedText::Type::Correction:
        case MarkedText::Type::DictationAlternatives:
        case MarkedText::Type::Unmarked:              break;
        case MarkedText::Type::GrammarError:
        case MarkedText::Type::SpellingError:
          // (::grammar-error and ::spelling-error never apply, as there are no document markers; see
          // DIFFERENCES.md.)
          break;
        case MarkedText::Type::Highlight:
        {
          auto renderStyle = renderer.Parent()->GetUncachedPseudoStyle(
            css::PseudoElementRequest(css::PseudoElementType::Highlight, markedText.HighlightName),
            &renderer.Style());
          ComputeStyleForPseudoElementStyle(style, renderStyle.get(), paintInfo);
          break;
        }
        case MarkedText::Type::FragmentHighlight:
        {
          if (auto *renderStyle = renderer.TargetTextPseudoStyle())
          {
            ComputeStyleForPseudoElementStyle(style, renderStyle, paintInfo);
            break;
          }

          style.BackgroundColor = RenderTheme::Singleton().AnnotationHighlightBackgroundColor(
            css::ColorOption::UseSystemAppearance);
          style.TextStyles.FillColor = RenderTheme::Singleton().AnnotationHighlightForegroundColor(
            css::ColorOption::UseSystemAppearance);
          break;
        }
        case MarkedText::Type::TextExtractionHighlight:
          // FIXME: This just uses the same color as annotation highlights for now, but we may eventually
          // require a different appearance.
          style.BackgroundColor = RenderTheme::Singleton().AnnotationHighlightBackgroundColor(
            css::ColorOption::UseSystemAppearance);
          style.TextStyles.FillColor = RenderTheme::Singleton().AnnotationHighlightForegroundColor(
            css::ColorOption::UseSystemAppearance);
          break;
        case MarkedText::Type::TextMatch:
          // Text matches always use the light system appearance.
          style.BackgroundColor =
            RenderTheme::Singleton().TextSearchHighlightColor(css::ColorOption::UseSystemAppearance);
          break;
        case MarkedText::Type::DraggedContent:     style.Alpha = 0.25; break;
        case MarkedText::Type::TransparentContent: style.Alpha = 0.0; break;
        case MarkedText::Type::Selection:
        {
          style.TextStyles = ComputeTextSelectionPaintStyle(style.TextStyles, renderer, lineStyle, paintInfo,
                                                            style.TextShadow);

          Colour selectionBackgroundColor = renderer.SelectionBackgroundColor();
          style.BackgroundColor = selectionBackgroundColor;
          if (selectionBackgroundColor.IsValid() && selectionBackgroundColor.IsVisible()
              && style.TextStyles.FillColor == selectionBackgroundColor)
          {
            style.BackgroundColor = selectionBackgroundColor.InvertedColourWithAlpha(1.0);
          }
          break;
        }
      }
      StyledMarkedText styledMarkedText = markedText;
      styledMarkedText.MarkedStyle = krys::move(style);
      return styledMarkedText;
    }

    KRYS_NODISCARD bool IsAnchor(const Node *node) noexcept
    {
      auto *element = DynamicDowncast<HTMLElement>(node);
      return element && Is<HTMLAnchorElement>(*element);
    }

    void CollectStylesForRenderer(TextDecorationPainter::Styles &result, const RenderObject &renderer,
                                  css::computed::TextDecorationLine remainingDecorations, bool firstLineStyle,
                                  EnumSet<PaintBehavior> paintBehavior) noexcept
    {
      using Flag = css::computed::TextDecorationLine::Flag;

      auto extractDecorations =
        [&](const css::ComputedStyle &style, css::computed::TextDecorationLine decorations)
      {
        if (!decorations.ContainsAny({Flag::Underline, Flag::Overline, Flag::LineThrough}))
        {
          return;
        }

        auto color = TextDecorationPainter::DecorationColor(style, paintBehavior);
        auto decorationStyle = style.TextDecorationStyle();

        if (decorations.HasUnderline())
        {
          remainingDecorations.Remove(Flag::Underline);
          result.Underline.DecorationColor = color;
          result.Underline.DecorationStyle = decorationStyle;
        }
        if (decorations.HasOverline())
        {
          remainingDecorations.Remove(Flag::Overline);
          result.Overline.DecorationColor = color;
          result.Overline.DecorationStyle = decorationStyle;
        }
        if (decorations.HasLineThrough())
        {
          remainingDecorations.Remove(Flag::LineThrough);
          result.Linethrough.DecorationColor = color;
          result.Linethrough.DecorationStyle = decorationStyle;
        }
      };

      auto styleForRenderer = [&](const RenderObject &renderer) -> const css::ComputedStyle &
      {
        return firstLineStyle ? renderer.FirstLineStyle() : renderer.Style();
      };

      const RenderObject *current = &renderer;
      do
      {
        const auto &style = styleForRenderer(*current);
        extractDecorations(style, style.TextDecorationLine());

        if (current->Style().Display() == css::computed::Display::RubyAnnotation)
        {
          return;
        }

        current = current->Parent();

        if (remainingDecorations.IsNone())
        {
          break;
        }

      } while (current && !IsAnchor(current->GetNode()));

      // If we bailed out, use the element we bailed out at (typically a <font> or <a> element).
      if (!remainingDecorations.IsNone() && current)
      {
        extractDecorations(styleForRenderer(*current), remainingDecorations);
      }
    }
  }

  List<MarkedText> CollectMarkedTextsForHighlights(const RenderText &renderer,
                                                   const TextBoxSelectableRange &selectableRange,
                                                   MarkedText::PaintPhase phase) noexcept
  {
    List<MarkedText> markedTexts;
    RenderHighlight renderHighlight;
    auto &parentRenderer = *renderer.Parent();
    auto &parentStyle = parentRenderer.Style();
    auto &document = renderer.GetDocument();
    if (auto *highlightRegistry = document.HighlightRegistryIfExists())
    {
      for (auto &highlightName : highlightRegistry->HighlightNames())
      {
        auto renderStyle = parentRenderer.GetUncachedPseudoStyle(
          css::PseudoElementRequest(css::PseudoElementType::Highlight, highlightName), &parentStyle);
        if (!renderStyle)
        {
          continue;
        }
        if (renderStyle->TextDecorationLineInEffect().IsNone() && phase == MarkedText::PaintPhase::Decoration)
        {
          continue;
        }
        auto *highlight = highlightRegistry->Get(highlightName);
        for (auto &highlightRange : highlight->HighlightRanges())
        {
          if (!renderHighlight.SetRenderRange(*highlightRange))
          {
            continue;
          }
          // A collapsed range highlights nothing, live or static.
          if (highlightRange->Range().Collapsed())
          {
            continue;
          }
          // A range in another tree, or an invalid static range, is ignored.
          // https://drafts.csswg.org/css-highlight-api-1/#range-invalidation
          auto &range = highlightRange->Range();
          if (&dom::TreeQueries::ShadowIncludingRoot(*range.StartContainer()) != &document
              || &dom::TreeQueries::ShadowIncludingRoot(*range.EndContainer()) != &document)
          {
            continue;
          }
          if (auto *staticRange = DynamicDowncast<dom::StaticRange>(range);
              staticRange && !staticRange->IsValid())
          {
            continue;
          }
          // FIXME: Potentially move this check elsewhere, to where we collect this range information.
          auto hasRenderer = [&]
          {
            for (auto &node : dom::IntersectingNodes(dom::CreateSimpleRange(highlightRange->Range())))
            {
              if (node.Renderer())
              {
                return true;
              }
            }
            return false;
          }();
          if (!hasRenderer)
          {
            continue;
          }

          auto [highlightStart, highlightEnd] = renderHighlight.RangeForTextBox(renderer, selectableRange);

          if (highlightStart < highlightEnd)
          {
            // Kept in paint order: by priority, then by registration, so the most recently registered of
            // equal priority is on top. https://drafts.csswg.org/css-highlight-api-1/#priorities
            int32 currentPriority = highlight->Priority();
            auto it = std::ranges::upper_bound(markedTexts, currentPriority, {}, &MarkedText::Priority);
            markedTexts.insert(it, MarkedText(highlightStart, highlightEnd, MarkedText::Type::Highlight,
                                              highlightName, currentPriority));
          }
        }
      }
    }

    auto appendMarkedTextHighlights = [&](const HighlightRegistry &registry, MarkedText::Type markedTextType)
    {
      for (auto &[name, highlight] : registry.Map())
      {
        for (auto &highlightRange : highlight->HighlightRanges())
        {
          if (!renderHighlight.SetRenderRange(*highlightRange))
          {
            continue;
          }

          auto [highlightStart, highlightEnd] = renderHighlight.RangeForTextBox(renderer, selectableRange);
          if (highlightStart < highlightEnd)
          {
            markedTexts.emplace_back(highlightStart, highlightEnd, markedTextType);
          }
        }
      }
    };

    if (auto *registry = document.FragmentHighlightRegistryIfExists())
    {
      appendMarkedTextHighlights(*registry, MarkedText::Type::FragmentHighlight);
    }

    // (There are no text extraction or app highlights; see DIFFERENCES.md.)
    return markedTexts;
  }

  TextPaintStyle ComputeTextPaintStyle(const RenderText &renderer, const css::ComputedStyle &lineStyle,
                                       const PaintInfo &paintInfo) noexcept
  {
    TextPaintStyle paintStyle;

    auto viewportSize = renderer.View().FrameView().Size();
    paintStyle.StrokeWidth = css::used::StrokeWidth(lineStyle, viewportSize);
    paintStyle.PaintOrder = lineStyle.PaintOrder();
    paintStyle.Join = css::ConvertToPlatform(lineStyle.StrokeLinejoin());
    paintStyle.Cap = css::ConvertToPlatform(lineStyle.StrokeLinecap());
    paintStyle.MiterLimit = lineStyle.StrokeMiterLimit().Value.Value;

    if (paintInfo.ForceTextColor())
    {
      paintStyle.FillColor = paintInfo.ForcedTextColor();
      paintStyle.StrokeColor = paintInfo.ForcedTextColor();
      paintStyle.EmphasisMarkColor = paintInfo.ForcedTextColor();
      return paintStyle;
    }

    paintStyle.FillColor = lineStyle.ColorResolvingCurrentColor(css::PropertyId::Color);

    bool forceBackgroundToWhite = false;
    if (renderer.GetDocument().Printing())
    {
      if (lineStyle.PrintColorAdjust() == css::computed::PrintColorAdjust::Economy)
      {
        forceBackgroundToWhite = true;
      }

      if (forceBackgroundToWhite)
      {
        if (css::HasAnyBackgroundClipText(renderer.Style().BackgroundLayers()))
        {
          paintStyle.FillColor = Colour::black;
        }
      }
    }

    // Make the text fill color legible against a white background
    if (forceBackgroundToWhite)
    {
      paintStyle.FillColor = AdjustColorForVisibilityOnBackground(paintStyle.FillColor, Colour::white);
    }

    paintStyle.StrokeColor = css::used::StrokeColor(lineStyle);

    // Make the text stroke color legible against a white background
    if (forceBackgroundToWhite)
    {
      paintStyle.StrokeColor = AdjustColorForVisibilityOnBackground(paintStyle.StrokeColor, Colour::white);
    }

    paintStyle.EmphasisMarkColor = lineStyle.ColorResolvingCurrentColor(css::PropertyId::TextEmphasisColor);

    // Make the text stroke color legible against a white background
    if (forceBackgroundToWhite)
    {
      paintStyle.EmphasisMarkColor =
        AdjustColorForVisibilityOnBackground(paintStyle.EmphasisMarkColor, Colour::white);
    }

    return paintStyle;
  }

  StyledMarkedText::Style ComputeStyleForUnmarkedText(const RenderText &renderer,
                                                      const css::ComputedStyle &lineStyle, bool isFirstLine,
                                                      const PaintInfo &paintInfo) noexcept
  {
    StyledMarkedText::Style markedStyle;
    markedStyle.TextDecorationStyles = TextDecorationStylesForRenderer(
      renderer, lineStyle.TextDecorationLineInEffect(), isFirstLine, paintInfo.PaintBehavior);
    markedStyle.TextStyles = ComputeTextPaintStyle(renderer, lineStyle, paintInfo);
    markedStyle.TextShadow = paintInfo.ForceTextColor() ? css::computed::TextShadow {css::keywords::None {}}
                                                        : lineStyle.TextShadow();
    return markedStyle;
  }

  List<StyledMarkedText> SubdivideAndResolve(const List<MarkedText> &textsToSubdivide,
                                             const RenderText &renderer, bool isFirstLine,
                                             const PaintInfo &paintInfo)
  {
    if (textsToSubdivide.empty())
    {
      return {};
    }
    auto &lineStyle = isFirstLine ? renderer.FirstLineStyle() : renderer.Style();
    auto baseStyle = ComputeStyleForUnmarkedText(renderer, lineStyle, isFirstLine, paintInfo);
    return StyledMarkedText::SubdivideAndResolve(
      textsToSubdivide, baseStyle, [&](const MarkedText &markedText, const StyledMarkedText::Style &style)
      { return ResolveStyleForMarkedText(markedText, style, renderer, lineStyle, paintInfo).MarkedStyle; });
  }

  TextDecorationPainter::Styles
    TextDecorationStylesForRenderer(const RenderObject &renderer,
                                    css::computed::TextDecorationLine requestedDecorations,
                                    bool firstLineStyle, EnumSet<PaintBehavior> paintBehavior) noexcept
  {
    if (requestedDecorations.IsNone())
    {
      return {};
    }

    TextDecorationPainter::Styles result;
    CollectStylesForRenderer(result, renderer, requestedDecorations, false, paintBehavior);
    if (firstLineStyle)
    {
      CollectStylesForRenderer(result, renderer, requestedDecorations, true, paintBehavior);
    }
    return result;
  }
}
