#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleRareInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleRareInheritedData::StyleRareInheritedData() noexcept
      : HasExplicitlySetStrokeColor(false), HasExplicitlySetStrokeWidth(false),
        ColorScheme(css::computed::InitialColorScheme()), MathDepth(css::computed::InitialMathDepth()),
        RubyPosition(ToUnderlying(css::computed::InitialRubyPosition())),
        AccentColor(css::computed::InitialAccentColor()),
        BlockEllipsis(css::computed::InitialBlockEllipsis()), CaretColor(css::computed::InitialCaretColor()),
        DynamicRangeLimit(css::computed::InitialDynamicRangeLimit()),
        HangingPunctuation(css::computed::InitialHangingPunctuation().ToRaw()),
        HyphenateCharacter(css::computed::InitialHyphenateCharacter()),
        HyphenateLimitChars(css::computed::InitialHyphenateLimitChars()),
        HyphenateLimitLines(css::computed::InitialHyphenateLimitLines()),
        Hyphens(ToUnderlying(css::computed::InitialHyphens())),
        ImageOrientation(ToUnderlying(css::computed::InitialImageOrientation())),
        ImageRendering(ToUnderlying(css::computed::InitialImageRendering())),
        LineBreak(ToUnderlying(css::computed::InitialLineBreak())),
        LineFitEdge(css::computed::InitialLineFitEdge()),
        ListStyleImage(css::computed::InitialListStyleImage()),
        ListStyleType(css::computed::InitialListStyleType()),
        MathShift(ToUnderlying(css::computed::InitialMathShift())),
        MathStyle(ToUnderlying(css::computed::InitialMathStyle())), Orphans(css::computed::InitialOrphans()),
        OverflowWrap(ToUnderlying(css::computed::InitialOverflowWrap())),
        PaintOrder(css::computed::InitialPaintOrder().ToRaw()), Quotes(css::computed::InitialQuotes()),
        RubyAlign(ToUnderlying(css::computed::InitialRubyAlign())),
        RubyOverhang(ToUnderlying(css::computed::InitialRubyOverhang())),
        ScrollbarColor(css::computed::InitialScrollbarColor()),
        SpeakAs(css::computed::InitialSpeakAs().ToRaw()), StrokeColor(css::computed::InitialStrokeColor()),
        CapStyle(ToUnderlying(css::computed::InitialCapStyle())),
        JoinStyle(ToUnderlying(css::computed::InitialJoinStyle())),
        StrokeMiterLimit(css::computed::InitialStrokeMiterLimit()),
        StrokeWidth(css::computed::InitialStrokeWidth()), TabSize(css::computed::InitialTabSize()),
        TextAlignLast(ToUnderlying(css::computed::InitialTextAlignLast())),
        TextBoxEdge(css::computed::InitialTextBoxEdge()),
        TextCombine(ToUnderlying(css::computed::InitialTextCombine())),
        TextDecorationSkipInk(ToUnderlying(css::computed::InitialTextDecorationSkipInk())),
        TextEmphasisColor(css::computed::InitialTextEmphasisColor()),
        TextEmphasisPosition(css::computed::InitialTextEmphasisPosition().ToRaw()),
        TextEmphasisStyle(css::computed::InitialTextEmphasisStyle()),
        TextIndent(css::computed::InitialTextIndent()),
        TextJustify(ToUnderlying(css::computed::InitialTextJustify())),
        TextShadow(css::computed::InitialTextShadow()),
        TextUnderlineOffset(css::computed::InitialTextUnderlineOffset()),
        TextUnderlinePosition(css::computed::InitialTextUnderlinePosition().ToRaw()),
        UserSelect(ToUnderlying(css::computed::InitialUserSelect())), Widows(css::computed::InitialWidows()),
        WordBreak(ToUnderlying(css::computed::InitialWordBreak())),
        TextSecurity(ToUnderlying(css::computed::InitialTextSecurity())),
        UserModify(ToUnderlying(css::computed::InitialUserModify())),
        UsedZoom(css::ToUsed<float>(css::computed::InitialZoom())), DeviceScaleFactor(1.0f),
        CursorImages(css::computed::InitialCursor().Images),
        CustomProperties(css::computed::CustomPropertyMap::Create()),
        UsedTouchAction(css::computed::InitialTouchAction()),
        LineBoxSizing(ToUnderlying(web::LineBoxSizing::Normal)),
        UsedContentVisibility(ToUnderlying(css::computed::ContentVisibility::Visible)), EffectiveInert(false),
        EffectivelyTransparent(false), IsInSubtreeWithBlendMode(false), IsForceHidden(false),
        AutoRevealsWhenFound(false), InsideSubmitButton(false)
  {
  }

  StyleRareInheritedData::StyleRareInheritedData(const StyleRareInheritedData &other) noexcept
      : RefCounted(), HasExplicitlySetStrokeColor(other.HasExplicitlySetStrokeColor),
        HasExplicitlySetStrokeWidth(other.HasExplicitlySetStrokeWidth), ColorScheme(other.ColorScheme),
        MathDepth(other.MathDepth), RubyPosition(other.RubyPosition), AccentColor(other.AccentColor),
        BlockEllipsis(other.BlockEllipsis), CaretColor(other.CaretColor),
        DynamicRangeLimit(other.DynamicRangeLimit), HangingPunctuation(other.HangingPunctuation),
        HyphenateCharacter(other.HyphenateCharacter), HyphenateLimitChars(other.HyphenateLimitChars),
        HyphenateLimitLines(other.HyphenateLimitLines), Hyphens(other.Hyphens),
        ImageOrientation(other.ImageOrientation), ImageRendering(other.ImageRendering),
        LineBreak(other.LineBreak), LineFitEdge(other.LineFitEdge), ListStyleImage(other.ListStyleImage),
        ListStyleType(other.ListStyleType), MathShift(other.MathShift), MathStyle(other.MathStyle),
        Orphans(other.Orphans), OverflowWrap(other.OverflowWrap), PaintOrder(other.PaintOrder),
        Quotes(other.Quotes), RubyAlign(other.RubyAlign), RubyOverhang(other.RubyOverhang),
        ScrollbarColor(other.ScrollbarColor), SpeakAs(other.SpeakAs), StrokeColor(other.StrokeColor),
        CapStyle(other.CapStyle), JoinStyle(other.JoinStyle), StrokeMiterLimit(other.StrokeMiterLimit),
        StrokeWidth(other.StrokeWidth), TabSize(other.TabSize), TextAlignLast(other.TextAlignLast),
        TextBoxEdge(other.TextBoxEdge), TextCombine(other.TextCombine),
        TextDecorationSkipInk(other.TextDecorationSkipInk), TextEmphasisColor(other.TextEmphasisColor),
        TextEmphasisPosition(other.TextEmphasisPosition), TextEmphasisStyle(other.TextEmphasisStyle),
        TextIndent(other.TextIndent), TextJustify(other.TextJustify), TextShadow(other.TextShadow),
        TextUnderlineOffset(other.TextUnderlineOffset), TextUnderlinePosition(other.TextUnderlinePosition),
        UserSelect(other.UserSelect), Widows(other.Widows), WordBreak(other.WordBreak),
        TextSecurity(other.TextSecurity), UserModify(other.UserModify), UsedZoom(other.UsedZoom),
        DeviceScaleFactor(other.DeviceScaleFactor), CursorImages(other.CursorImages),
        CustomProperties(other.CustomProperties), UsedTouchAction(other.UsedTouchAction),
        LineBoxSizing(other.LineBoxSizing), UsedContentVisibility(other.UsedContentVisibility),
        EffectiveInert(other.EffectiveInert), EffectivelyTransparent(other.EffectivelyTransparent),
        IsInSubtreeWithBlendMode(other.IsInSubtreeWithBlendMode), IsForceHidden(other.IsForceHidden),
        AutoRevealsWhenFound(other.AutoRevealsWhenFound), InsideSubmitButton(other.InsideSubmitButton)
  {
  }

  Ref<StyleRareInheritedData> StyleRareInheritedData::Create() noexcept
  {
    return AdoptRef(*new StyleRareInheritedData);
  }

  Ref<StyleRareInheritedData> StyleRareInheritedData::Copy() const noexcept
  {
    return AdoptRef(*new StyleRareInheritedData(*this));
  }

  bool StyleRareInheritedData::operator==(const StyleRareInheritedData &other) const noexcept
  {
    return HasExplicitlySetStrokeColor == other.HasExplicitlySetStrokeColor
           && HasExplicitlySetStrokeWidth == other.HasExplicitlySetStrokeWidth
           && ColorScheme == other.ColorScheme && MathDepth == other.MathDepth
           && RubyPosition == other.RubyPosition && AccentColor == other.AccentColor
           && BlockEllipsis == other.BlockEllipsis && CaretColor == other.CaretColor
           && DynamicRangeLimit == other.DynamicRangeLimit && HangingPunctuation == other.HangingPunctuation
           && HyphenateCharacter == other.HyphenateCharacter
           && HyphenateLimitChars == other.HyphenateLimitChars
           && HyphenateLimitLines == other.HyphenateLimitLines && Hyphens == other.Hyphens
           && ImageOrientation == other.ImageOrientation && ImageRendering == other.ImageRendering
           && LineBreak == other.LineBreak && LineFitEdge == other.LineFitEdge
           && ListStyleImage == other.ListStyleImage && ListStyleType == other.ListStyleType
           && MathShift == other.MathShift && MathStyle == other.MathStyle && Orphans == other.Orphans
           && OverflowWrap == other.OverflowWrap && PaintOrder == other.PaintOrder && Quotes == other.Quotes
           && RubyAlign == other.RubyAlign && RubyOverhang == other.RubyOverhang
           && ScrollbarColor == other.ScrollbarColor && SpeakAs == other.SpeakAs
           && StrokeColor == other.StrokeColor && CapStyle == other.CapStyle && JoinStyle == other.JoinStyle
           && StrokeMiterLimit == other.StrokeMiterLimit && StrokeWidth == other.StrokeWidth
           && TabSize == other.TabSize && TextAlignLast == other.TextAlignLast
           && TextBoxEdge == other.TextBoxEdge && TextCombine == other.TextCombine
           && TextDecorationSkipInk == other.TextDecorationSkipInk
           && TextEmphasisColor == other.TextEmphasisColor
           && TextEmphasisPosition == other.TextEmphasisPosition
           && TextEmphasisStyle == other.TextEmphasisStyle && TextIndent == other.TextIndent
           && TextJustify == other.TextJustify && TextShadow == other.TextShadow
           && TextUnderlineOffset == other.TextUnderlineOffset
           && TextUnderlinePosition == other.TextUnderlinePosition && UserSelect == other.UserSelect
           && Widows == other.Widows && WordBreak == other.WordBreak && TextSecurity == other.TextSecurity
           && UserModify == other.UserModify && UsedZoom == other.UsedZoom
           && DeviceScaleFactor == other.DeviceScaleFactor && CursorImages == other.CursorImages
           && CustomProperties == other.CustomProperties && UsedTouchAction == other.UsedTouchAction
           && LineBoxSizing == other.LineBoxSizing && UsedContentVisibility == other.UsedContentVisibility
           && EffectiveInert == other.EffectiveInert && EffectivelyTransparent == other.EffectivelyTransparent
           && IsInSubtreeWithBlendMode == other.IsInSubtreeWithBlendMode
           && IsForceHidden == other.IsForceHidden && AutoRevealsWhenFound == other.AutoRevealsWhenFound
           && InsideSubmitButton == other.InsideSubmitButton;
  }
}
