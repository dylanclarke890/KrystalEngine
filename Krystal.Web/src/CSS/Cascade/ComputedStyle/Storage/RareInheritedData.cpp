#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  RareInheritedData::RareInheritedData() noexcept
      : HasExplicitlySetStrokeColor(false), HasExplicitlySetStrokeWidth(false), DeviceScaleFactor(1.0f),
        CustomProperties(css::computed::CustomPropertyMap::Create()),
        LineBoxSizing(ToUnderlying(web::LineBoxSizing::Normal)), EffectiveInert(false),
        EffectivelyTransparent(false), IsInSubtreeWithBlendMode(false), IsForceHidden(false),
        AutoRevealsWhenFound(false), InsideSubmitButton(false)
  {
  }

  RareInheritedData::RareInheritedData(const RareInheritedData &other) noexcept
      : RefCounted(), HasExplicitlySetStrokeColor(other.HasExplicitlySetStrokeColor),
        HasExplicitlySetStrokeWidth(other.HasExplicitlySetStrokeWidth), Break(other.Break),
        FillStroke(other.FillStroke), SVG(other.SVG), UsedPointerEvents(other.UsedPointerEvents),
        UI(other.UI), FilterEffects(other.FilterEffects), Images(other.Images), Masking(other.Masking),
        UsedTextDecoration(other.UsedTextDecoration), Inline(other.Inline), Fonts(other.Fonts),
        WritingModes(other.WritingModes), Lists(other.Lists), TextDecoration(other.TextDecoration),
        Text(other.Text), Tables(other.Tables), Overflow(other.Overflow), UsedViewport(other.UsedViewport),
        UsedContain(other.UsedContain), Speech(other.Speech), Scrollbars(other.Scrollbars), Ruby(other.Ruby),
        MathML(other.MathML), Content(other.Content), ColorHDR(other.ColorHDR),
        ColorAdjust(other.ColorAdjust), DeviceScaleFactor(other.DeviceScaleFactor),
        CustomProperties(other.CustomProperties), LineBoxSizing(other.LineBoxSizing),
        EffectiveInert(other.EffectiveInert), EffectivelyTransparent(other.EffectivelyTransparent),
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
           && FillStroke == other.FillStroke && SVG == other.SVG
           && UsedPointerEvents == other.UsedPointerEvents && UI == other.UI
           && FilterEffects == other.FilterEffects && Images == other.Images && Masking == other.Masking
           && UsedTextDecoration == other.UsedTextDecoration && Inline == other.Inline && Fonts == other.Fonts
           && WritingModes == other.WritingModes && Lists == other.Lists
           && TextDecoration == other.TextDecoration && Text == other.Text && Tables == other.Tables
           && Overflow == other.Overflow && UsedViewport == other.UsedViewport
           && UsedContain == other.UsedContain && Speech == other.Speech && Scrollbars == other.Scrollbars
           && Ruby == other.Ruby && MathML == other.MathML && Content == other.Content
           && ColorHDR == other.ColorHDR && ColorAdjust == other.ColorAdjust
           && DeviceScaleFactor == other.DeviceScaleFactor && CustomProperties == other.CustomProperties
           && LineBoxSizing == other.LineBoxSizing && EffectiveInert == other.EffectiveInert
           && EffectivelyTransparent == other.EffectivelyTransparent
           && IsInSubtreeWithBlendMode == other.IsInSubtreeWithBlendMode
           && IsForceHidden == other.IsForceHidden && AutoRevealsWhenFound == other.AutoRevealsWhenFound
           && InsideSubmitButton == other.InsideSubmitButton;
  }
}
