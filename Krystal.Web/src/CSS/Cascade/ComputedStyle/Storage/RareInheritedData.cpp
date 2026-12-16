#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  RareInheritedData::RareInheritedData() noexcept
      : HasExplicitlySetStrokeColor(false), HasExplicitlySetStrokeWidth(false),
        PaintOrder(css::computed::InitialPaintOrder().ToRaw()),
        StrokeColor(css::computed::InitialStrokeColor()),
        CapStyle(ToUnderlying(css::computed::InitialCapStyle())),
        JoinStyle(ToUnderlying(css::computed::InitialJoinStyle())),
        StrokeMiterLimit(css::computed::InitialStrokeMiterLimit()),
        StrokeWidth(css::computed::InitialStrokeWidth()), DeviceScaleFactor(1.0f),
        CustomProperties(css::computed::CustomPropertyMap::Create()),
        LineBoxSizing(ToUnderlying(web::LineBoxSizing::Normal)), EffectiveInert(false),
        EffectivelyTransparent(false), IsInSubtreeWithBlendMode(false), IsForceHidden(false),
        AutoRevealsWhenFound(false), InsideSubmitButton(false)
  {
  }

  RareInheritedData::RareInheritedData(const RareInheritedData &other) noexcept
      : RefCounted(), HasExplicitlySetStrokeColor(other.HasExplicitlySetStrokeColor),
        HasExplicitlySetStrokeWidth(other.HasExplicitlySetStrokeWidth), Break(other.Break),
        UsedPointerEvents(other.UsedPointerEvents), UI(other.UI), FilterEffects(other.FilterEffects),
        Images(other.Images), Masking(other.Masking), UsedTextDecoration(other.UsedTextDecoration),
        Inline(other.Inline), Fonts(other.Fonts), WritingModes(other.WritingModes), Lists(other.Lists),
        TextDecoration(other.TextDecoration), Text(other.Text), Tables(other.Tables),
        Overflow(other.Overflow), UsedViewport(other.UsedViewport), UsedContain(other.UsedContain),
        Speech(other.Speech), Scrollbars(other.Scrollbars), Ruby(other.Ruby), MathML(other.MathML),
        Content(other.Content), ColorHDR(other.ColorHDR), ColorAdjust(other.ColorAdjust),
        PaintOrder(other.PaintOrder), StrokeColor(other.StrokeColor), CapStyle(other.CapStyle),
        JoinStyle(other.JoinStyle), StrokeMiterLimit(other.StrokeMiterLimit), StrokeWidth(other.StrokeWidth),
        DeviceScaleFactor(other.DeviceScaleFactor), CustomProperties(other.CustomProperties),
        LineBoxSizing(other.LineBoxSizing), EffectiveInert(other.EffectiveInert),
        EffectivelyTransparent(other.EffectivelyTransparent),
        IsInSubtreeWithBlendMode(other.IsInSubtreeWithBlendMode), IsForceHidden(other.IsForceHidden),
        AutoRevealsWhenFound(other.AutoRevealsWhenFound), InsideSubmitButton(other.InsideSubmitButton)
  {
  }

  Ref<RareInheritedData> RareInheritedData::Create() noexcept
  {
    return AdoptRef(*new RareInheritedData);
  }

  Ref<RareInheritedData> RareInheritedData::Copy() const noexcept
  {
    return AdoptRef(*new RareInheritedData(*this));
  }

  bool RareInheritedData::operator==(const RareInheritedData &other) const noexcept
  {
    return HasExplicitlySetStrokeColor == other.HasExplicitlySetStrokeColor
           && HasExplicitlySetStrokeWidth == other.HasExplicitlySetStrokeWidth && Break == other.Break
           && UsedPointerEvents == other.UsedPointerEvents && UI == other.UI
           && FilterEffects == other.FilterEffects && Images == other.Images && Masking == other.Masking
           && UsedTextDecoration == other.UsedTextDecoration && Inline == other.Inline && Fonts == other.Fonts
           && WritingModes == other.WritingModes && Lists == other.Lists
           && TextDecoration == other.TextDecoration && Text == other.Text && Tables == other.Tables
           && Overflow == other.Overflow && UsedViewport == other.UsedViewport
           && UsedContain == other.UsedContain && Speech == other.Speech && Scrollbars == other.Scrollbars
           && Ruby == other.Ruby && MathML == other.MathML && Content == other.Content
           && ColorHDR == other.ColorHDR && ColorAdjust == other.ColorAdjust && PaintOrder == other.PaintOrder
           && StrokeColor == other.StrokeColor && CapStyle == other.CapStyle && JoinStyle == other.JoinStyle
           && StrokeMiterLimit == other.StrokeMiterLimit && StrokeWidth == other.StrokeWidth
           && DeviceScaleFactor == other.DeviceScaleFactor && CustomProperties == other.CustomProperties
           && LineBoxSizing == other.LineBoxSizing && EffectiveInert == other.EffectiveInert
           && EffectivelyTransparent == other.EffectivelyTransparent
           && IsInSubtreeWithBlendMode == other.IsInSubtreeWithBlendMode
           && IsForceHidden == other.IsForceHidden && AutoRevealsWhenFound == other.AutoRevealsWhenFound
           && InsideSubmitButton == other.InsideSubmitButton;
  }
}
