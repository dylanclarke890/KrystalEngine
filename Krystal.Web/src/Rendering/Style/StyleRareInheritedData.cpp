/*
 * Copyright (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2004-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Rendering/Style/StyleRareInheritedData.hpp"

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"

#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"

namespace krys::web
{
  StyleRareInheritedData::StyleRareInheritedData() noexcept
      : UsedZoom(css::Evaluate<float>(css::ComputedStyle::InitialZoom())),
        TextEmphasisColor(css::ComputedStyle::InitialTextEmphasisColor()),
        CaretColor(css::ComputedStyle::InitialCaretColor()),
        AccentColor(css::ComputedStyle::InitialAccentColor()),
        ScrollbarColor(css::ComputedStyle::InitialScrollbarColor()),
        TextEmphasisStyle(css::ComputedStyle::InitialTextEmphasisStyle()),
        Quotes(css::ComputedStyle::InitialQuotes()), StrokeColor(css::ComputedStyle::InitialStrokeColor()),
        ColorScheme(css::ComputedStyle::InitialColorScheme()),
        CursorImages(css::ComputedStyle::InitialCursor().Images),
        ListStyleType(css::ComputedStyle::InitialListStyleType()),
        BlockEllipsis(css::ComputedStyle::InitialBlockEllipsis()),
        TextIndent(css::ComputedStyle::InitialTextIndent()),
        ListStyleImage(css::ComputedStyle::InitialListStyleImage()),
        DynamicRangeLimit(css::ComputedStyle::InitialDynamicRangeLimit()),
        TextShadow(css::ComputedStyle::InitialTextShadow()),
        HyphenateCharacter(css::ComputedStyle::InitialHyphenateCharacter()),
        CustomProperties(css::CustomPropertyData::Create()),
        StrokeWidth(css::ComputedStyle::InitialStrokeWidth()),
        TextUnderlineOffset(css::ComputedStyle::InitialTextUnderlineOffset()),
        TabSize(css::ComputedStyle::InitialTabSize()),
        StrokeMiterLimit(css::ComputedStyle::InitialStrokeMiterLimit()),
        MathDepth(css::ComputedStyle::InitialMathDepth()),
        TextBoxEdge(css::ComputedStyle::InitialTextBoxEdge()),
        LineFitEdge(css::ComputedStyle::InitialLineFitEdge()), Widows(css::ComputedStyle::InitialWidows()),
        Orphans(css::ComputedStyle::InitialOrphans()),
        HyphenateLimitChars(css::ComputedStyle::InitialHyphenateLimitChars()),
        HyphenateLimitLines(css::ComputedStyle::InitialHyphenateLimitLines()),
        UsedTouchAction(css::ComputedStyle::InitialTouchAction()),
        TextSecurity(static_cast<unsigned>(css::ComputedStyle::InitialTextSecurity())),

        WordBreak(static_cast<unsigned>(css::ComputedStyle::InitialWordBreak())),
        OverflowWrap(static_cast<unsigned>(css::ComputedStyle::InitialOverflowWrap())),

        UserSelect(static_cast<unsigned>(css::ComputedStyle::InitialUserSelect())),
        SpeakAs(static_cast<unsigned>(css::ComputedStyle::InitialSpeakAs().ToRaw())),

        TextCombine(static_cast<unsigned>(css::ComputedStyle::InitialTextCombine())),
        TextEmphasisPosition(
          static_cast<unsigned>(css::ComputedStyle::InitialTextEmphasisPosition().ToRaw())),
        TextUnderlinePosition(
          static_cast<unsigned>(css::ComputedStyle::InitialTextUnderlinePosition().ToRaw())),
        LineBoxSizing(static_cast<unsigned>(web::LineBoxSizing::Normal)),
        ImageOrientation(static_cast<unsigned>(css::ComputedStyle::InitialImageOrientation())),
        ImageRendering(static_cast<unsigned>(css::ComputedStyle::InitialImageRendering())),
        TextAlignLast(static_cast<unsigned>(css::ComputedStyle::InitialTextAlignLast())),
        TextJustify(static_cast<unsigned>(css::ComputedStyle::InitialTextJustify())),
        TextDecorationSkipInk(static_cast<unsigned>(css::ComputedStyle::InitialTextDecorationSkipInk())),
        MathShift(static_cast<unsigned>(css::ComputedStyle::InitialMathShift())),
        MathStyle(static_cast<unsigned>(css::ComputedStyle::InitialMathStyle())),
        RubyPosition(static_cast<unsigned>(css::ComputedStyle::InitialRubyPosition())),
        RubyAlign(static_cast<unsigned>(css::ComputedStyle::InitialRubyAlign())),
        RubyOverhang(static_cast<unsigned>(css::ComputedStyle::InitialRubyOverhang())),
        HangingPunctuation(static_cast<unsigned>(css::ComputedStyle::InitialHangingPunctuation().ToRaw())),
        PaintOrder(static_cast<unsigned>(css::ComputedStyle::InitialPaintOrder().GetType())),
        CapStyle(static_cast<unsigned>(css::ComputedStyle::InitialCapStyle())),
        JoinStyle(static_cast<unsigned>(css::ComputedStyle::InitialJoinStyle()))

  {
  }

  inline StyleRareInheritedData::StyleRareInheritedData(const StyleRareInheritedData &o) noexcept
      : UsedZoom(o.UsedZoom), DeviceScaleFactor(o.DeviceScaleFactor), TextEmphasisColor(o.TextEmphasisColor),
        CaretColor(o.CaretColor), AccentColor(o.AccentColor), ScrollbarColor(o.ScrollbarColor),
        TextEmphasisStyle(o.TextEmphasisStyle), Quotes(o.Quotes), StrokeColor(o.StrokeColor),
        ColorScheme(o.ColorScheme), CursorImages(o.CursorImages), ListStyleType(o.ListStyleType),
        BlockEllipsis(o.BlockEllipsis), TextIndent(o.TextIndent), ListStyleImage(o.ListStyleImage),
        DynamicRangeLimit(o.DynamicRangeLimit), TextShadow(o.TextShadow),
        HyphenateCharacter(o.HyphenateCharacter), CustomProperties(o.CustomProperties),
        EventListenerRegionTypes(o.EventListenerRegionTypes), StrokeWidth(o.StrokeWidth),
        TextUnderlineOffset(o.TextUnderlineOffset), TabSize(o.TabSize), StrokeMiterLimit(o.StrokeMiterLimit),
        MathDepth(o.MathDepth), TextBoxEdge(o.TextBoxEdge), LineFitEdge(o.LineFitEdge), Widows(o.Widows),
        Orphans(o.Orphans), HyphenateLimitChars(o.HyphenateLimitChars),
        HyphenateLimitLines(o.HyphenateLimitLines), UsedTouchAction(o.UsedTouchAction),
        TextSecurity(o.TextSecurity), UserModify(o.UserModify), WordBreak(o.WordBreak),
        OverflowWrap(o.OverflowWrap), LineBreak(o.LineBreak), UserSelect(o.UserSelect), SpeakAs(o.SpeakAs),
        Hyphens(o.Hyphens), TextCombine(o.TextCombine), TextEmphasisPosition(o.TextEmphasisPosition),
        TextUnderlinePosition(o.TextUnderlinePosition), LineBoxSizing(o.LineBoxSizing),
        ImageOrientation(o.ImageOrientation), ImageRendering(o.ImageRendering),
        TextAlignLast(o.TextAlignLast), TextJustify(o.TextJustify),
        TextDecorationSkipInk(o.TextDecorationSkipInk), MathShift(o.MathShift), MathStyle(o.MathStyle),
        RubyPosition(o.RubyPosition), RubyAlign(o.RubyAlign), RubyOverhang(o.RubyOverhang),
        HangingPunctuation(o.HangingPunctuation), PaintOrder(o.PaintOrder), CapStyle(o.CapStyle),
        JoinStyle(o.JoinStyle), HasExplicitlySetStrokeWidth(o.HasExplicitlySetStrokeWidth),
        HasExplicitlySetStrokeColor(o.HasExplicitlySetStrokeColor), EffectiveInert(o.EffectiveInert),
        EffectivelyTransparent(o.EffectivelyTransparent),
        IsInSubtreeWithBlendMode(o.IsInSubtreeWithBlendMode), IsForceHidden(o.IsForceHidden),
        UsedContentVisibility(o.UsedContentVisibility), AutoRevealsWhenFound(o.AutoRevealsWhenFound),
        InsideSubmitButton(o.InsideSubmitButton), EvaluationTimeZoomEnabled(o.EvaluationTimeZoomEnabled)
  {
    krys_debug_assert_msg(o == *this, "StyleRareInheritedData should be properly copied.");
  }

  Ref<StyleRareInheritedData> StyleRareInheritedData::Copy() const noexcept
  {
    return AdoptRef(*new StyleRareInheritedData(*this));
  }

  StyleRareInheritedData::~StyleRareInheritedData() noexcept = default;

  bool StyleRareInheritedData::operator==(const StyleRareInheritedData &o) const noexcept
  {
    return UsedZoom == o.UsedZoom && TextEmphasisColor == o.TextEmphasisColor && CaretColor == o.CaretColor
           && AccentColor == o.AccentColor && ScrollbarColor == o.ScrollbarColor
           && DynamicRangeLimit == o.DynamicRangeLimit && TextShadow == o.TextShadow
           && CursorImages == o.CursorImages && TextEmphasisStyle == o.TextEmphasisStyle
           && TextIndent == o.TextIndent && TextUnderlineOffset == o.TextUnderlineOffset
           && TextBoxEdge == o.TextBoxEdge && LineFitEdge == o.LineFitEdge
           && StrokeMiterLimit == o.StrokeMiterLimit && Widows == o.Widows && Orphans == o.Orphans
           && TextSecurity == o.TextSecurity && UserModify == o.UserModify && WordBreak == o.WordBreak
           && OverflowWrap == o.OverflowWrap && LineBreak == o.LineBreak && UserSelect == o.UserSelect
           && SpeakAs == o.SpeakAs && Hyphens == o.Hyphens && HyphenateLimitChars == o.HyphenateLimitChars
           && HyphenateLimitLines == o.HyphenateLimitLines && ColorScheme == o.ColorScheme
           && TextCombine == o.TextCombine && TextEmphasisPosition == o.TextEmphasisPosition
           && LineBoxSizing == o.LineBoxSizing && HyphenateCharacter == o.HyphenateCharacter
           && Quotes == o.Quotes && TabSize == o.TabSize && ImageOrientation == o.ImageOrientation
           && ImageRendering == o.ImageRendering && TextAlignLast == o.TextAlignLast
           && TextJustify == o.TextJustify && TextDecorationSkipInk == o.TextDecorationSkipInk
           && TextUnderlinePosition == o.TextUnderlinePosition && RubyPosition == o.RubyPosition
           && RubyAlign == o.RubyAlign && RubyOverhang == o.RubyOverhang
           && HangingPunctuation == o.HangingPunctuation && PaintOrder == o.PaintOrder
           && CapStyle == o.CapStyle && JoinStyle == o.JoinStyle
           && HasExplicitlySetStrokeWidth == o.HasExplicitlySetStrokeWidth
           && HasExplicitlySetStrokeColor == o.HasExplicitlySetStrokeColor && MathShift == o.MathShift
           && MathStyle == o.MathStyle && IsInSubtreeWithBlendMode == o.IsInSubtreeWithBlendMode
           && IsForceHidden == o.IsForceHidden && AutoRevealsWhenFound == o.AutoRevealsWhenFound
           && UsedTouchAction == o.UsedTouchAction && EventListenerRegionTypes == o.EventListenerRegionTypes
           && EffectiveInert == o.EffectiveInert && EffectivelyTransparent == o.EffectivelyTransparent
           && UsedContentVisibility == o.UsedContentVisibility && InsideSubmitButton == o.InsideSubmitButton
           && StrokeWidth == o.StrokeWidth && StrokeColor == o.StrokeColor
           && CustomProperties == o.CustomProperties && ListStyleImage == o.ListStyleImage
           && ListStyleType == o.ListStyleType && BlockEllipsis == o.BlockEllipsis
           && EvaluationTimeZoomEnabled == o.EvaluationTimeZoomEnabled
           && DeviceScaleFactor == o.DeviceScaleFactor && MathDepth == o.MathDepth;
  }
}
