/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineLevelBox.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/VerticalAlign.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBoxInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

namespace krys::web::layout
{
  namespace
  {
    template <typename PreferredLineHeightFunctor>
    KRYS_NODISCARD InlineLevelBox::VerticalAlignment
      ToInlineBoxLevelVerticalAlign(const css::computed::VerticalAlign &verticalAlign,
                                    PreferredLineHeightFunctor &&preferredLineHeightFunctor) noexcept
    {
      return verticalAlign.SwitchOn(
        [&](const css::computed::VerticalAlign::Length &length) -> InlineLevelBox::VerticalAlignment
        {
          return style::Evaluate<InlineLayoutUnit>(
            length, std::forward<PreferredLineHeightFunctor>(preferredLineHeightFunctor),
            style::ZoomNeeded {});
        },
        [](const auto &keyword) -> InlineLevelBox::VerticalAlignment { return keyword; });
    }
  }

  InlineLevelBox::InlineLevelBox(const Box &layoutBox, const RenderStyle &style, InlineLayoutUnit logicalLeft,
                                 InlineLayoutSize logicalSize, Type type,
                                 EnumSet<PositionWithinLayoutBox> positionWithinLayoutBox) noexcept
      : _layoutBox(&layoutBox), _logicalRect({}, logicalLeft, logicalSize.Width(), logicalSize.Height()),
        // Normally we set inline box's has-content state as we come across child content, but ruby
        // annotations are not visible to inline layout.
        _hasContent(layoutBox.IsRubyBase() && layoutBox.AssociatedRubyAnnotationBox()),
        _isFirstWithinLayoutBox(positionWithinLayoutBox.contains(PositionWithinLayoutBox::First)),
        _isLastWithinLayoutBox(positionWithinLayoutBox.contains(PositionWithinLayoutBox::Last)), _type(type),
        _style({&style.GetFontCascade().MetricsOfPrimaryFont(), &style.LineHeight(), style.TextBoxTrim(),
                style.TextBoxEdge(), style.LineFitEdge(), style.UsedZoomForLength(), style.LineBoxContain(),
                InlineLayoutUnit(style.GetFontCascade().GetFontDescription().ComputedSize),
                css::keywords::Baseline {}})
  {
    _style.VerticalAlignmentValue =
      ToInlineBoxLevelVerticalAlign(style.VerticalAlign(), [this] { return PreferredLineHeight(); });
  }

  InlineLevelBox InlineLevelBox::CreateAtomicInlineBox(const Box &layoutBox, const RenderStyle &style,
                                                       InlineLayoutUnit logicalLeft,
                                                       InlineLayoutUnit logicalWidth) noexcept
  {
    return {layoutBox, style, logicalLeft, {logicalWidth, {}}, Type::AtomicInlineBox};
  }

  InlineLevelBox InlineLevelBox::CreateGenericInlineLevelBox(const Box &layoutBox, const RenderStyle &style,
                                                             InlineLayoutUnit logicalLeft) noexcept
  {
    return {layoutBox, style, logicalLeft, {}, Type::GenericInlineLevelBox};
  }

  InlineLevelBox InlineLevelBox::CreateInlineBox(const Box &layoutBox, const RenderStyle &style,
                                                 InlineLayoutUnit logicalLeft, InlineLayoutUnit logicalWidth,
                                                 LineSpanningInlineBox isLineSpanning) noexcept
  {
    return {layoutBox,
            style,
            logicalLeft,
            {logicalWidth, {}},
            isLineSpanning == LineSpanningInlineBox::Yes ? Type::LineSpanningInlineBox : Type::InlineBox,
            {}};
  }

  InlineLevelBox InlineLevelBox::CreateLineBreakBox(const Box &layoutBox, const RenderStyle &style,
                                                    InlineLayoutUnit logicalLeft) noexcept
  {
    return {layoutBox, style, logicalLeft, {}, Type::LineBreakBox};
  }

  InlineLevelBox InlineLevelBox::CreateRootInlineBox(const Box &layoutBox, const RenderStyle &style,
                                                     InlineLayoutUnit logicalLeft,
                                                     InlineLayoutUnit logicalWidth) noexcept
  {
    return {layoutBox, style, logicalLeft, {logicalWidth, {}}, Type::RootInlineBox, {}};
  }

  InlineLayoutUnit InlineLevelBox::PreferredLineHeight() const noexcept
  {
    if (IsPreferredLineHeightFontMetricsBased())
    {
      return PrimarymetricsOfPrimaryFont().LineSpacing;
    }

    return krys::SwitchOn(
      *_style.LineHeight, [&](const css::keywords::Normal &) -> InlineLayoutUnit { return 0; },
      [&](const css::computed::LineHeight::Fixed &fixed) -> InlineLayoutUnit
      { return style::Evaluate<InlineLayoutUnit>(fixed, _style.ZoomFactor); },
      [&](const css::computed::LineHeight::Percentage &percentage) -> InlineLayoutUnit
      { return style::Evaluate<LayoutUnit>(percentage, LayoutUnit {FontSize()}).ToFloat(); },
      [&](const css::computed::LineHeight::Calc &calc) -> InlineLayoutUnit
      { return style::Evaluate<LayoutUnit>(calc, LayoutUnit {FontSize()}, _style.ZoomFactor).ToFloat(); });
  }

  bool InlineLevelBox::MayStretchLineBox() const noexcept
  {
    using Value = style::WebkitLineBoxContainValue;
    auto &lineBoxContain = _style.LineBoxContain;
    if (IsRootInlineBox())
    {
      return lineBoxContain.ContainsAny({Value::Block, Value::Inline})
             || (HasContent()
                 && lineBoxContain.ContainsAny({Value::InitialLetter, Value::Font, Value::Glyphs}));
    }

    if (IsAtomicInlineBox())
    {
      return lineBoxContain.contains(Value::Replaced);
    }

    if (IsInlineBox())
    {
      // Either the inline box itself is included or its text content through Glyph and Font.
      return lineBoxContain.ContainsAny({Value::Inline, Value::InlineBox})
             || (HasContent() && lineBoxContain.ContainsAny({Value::Font, Value::Glyphs}));
    }

    if (IsLineBreakBox())
    {
      return lineBoxContain.ContainsAny({Value::Inline, Value::InlineBox})
             || (HasContent() && lineBoxContain.ContainsAny({Value::Font, Value::Glyphs}));
    }

    return true;
  }
}
