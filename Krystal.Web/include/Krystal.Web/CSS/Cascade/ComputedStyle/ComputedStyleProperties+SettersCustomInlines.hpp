/*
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase+SettersInlines.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"

namespace krys::web::css
{
  inline bool ComputedStyleProperties::SetDirection(text::TextDirection bidiDirection) noexcept
  {
    if (GetWritingMode().ComputedTextDirection() == bidiDirection)
    {
      return false;
    }
    MutableWritingModesInheritedData().WritingMode.SetTextDirection(bidiDirection);
    return true;
  }

  inline bool ComputedStyleProperties::SetTextOrientation(TextOrientation textOrientation) noexcept
  {
    if (GetWritingMode().ComputedTextOrientation() == textOrientation)
    {
      return false;
    }
    MutableWritingModesInheritedData().WritingMode.SetTextOrientation(textOrientation);
    return true;
  }

  inline bool ComputedStyleProperties::SetWritingMode(StyleWritingMode mode) noexcept
  {
    if (GetWritingMode().ComputedWritingMode() == mode)
    {
      return false;
    }
    MutableWritingModesInheritedData().WritingMode.SetWritingMode(mode);
    return true;
  }

  inline bool ComputedStyleProperties::SetZoom(computed::Zoom zoom) noexcept
  {
    // Clamp the effective zoom value to avoid overflow in derived computations.
    // This matches other engines values for compatibility.
    constexpr float minEffectiveZoom = 1e-6f;
    constexpr float maxEffectiveZoom = 1e6f;
    std::ignore =
      SetUsedZoom(ClampTo<float>(UsedZoom() * css::ToUsed<float>(zoom), minEffectiveZoom, maxEffectiveZoom));

    if (CompareEqual(ViewportNonInheritedData().Zoom, zoom))
    {
      return false;
    }
    MutableViewportNonInheritedData().Zoom = zoom;
    return true;
  }

  // FIXME: Support properties that set more than one value when set.

  inline void ComputedStyleProperties::SetAppearance(computed::Appearance appearance) noexcept
  {
    if (UINonInheritedData().Appearance != appearance || UsedUINonInheritedData().Appearance != appearance)
    {
      MutableUINonInheritedData().Appearance = appearance;
      MutableUsedUINonInheritedData().Appearance = appearance;
    }
  }

  inline void ComputedStyleProperties::SetMixBlendMode(css::computed::MixBlendMode mode) noexcept
  {
    if (CompositingNonInheritedData().MixBlendMode != mode)
    {
      MutableCompositingNonInheritedData().MixBlendMode = mode;
    }

    bool isInSubtree = mode != computed::MixBlendMode::Normal;
    if (_inheritedData->IsInSubtreeWithBlendMode != isInSubtree)
    {
      _inheritedData.Access().IsInSubtreeWithBlendMode = isInSubtree;
    }
  }

  inline void ComputedStyleProperties::SetDisplay(computed::Display value) noexcept
  {
    if (DisplayNonInheritedData().OriginalDisplay != value
        || DisplayNonInheritedData().EffectiveDisplay != value)
    {
      auto &data = MutableDisplayNonInheritedData();
      data.OriginalDisplay = value;
      data.EffectiveDisplay = value;
    }
  }

  inline void ComputedStyleProperties::SetCursor(computed::Cursor cursor) noexcept
  {
    if (UIInheritedData().Cursor != cursor)
    {
      MutableUIInheritedData().Cursor = krys::move(cursor);
    }
  }

  // MARK: Support Font properties

  inline void ComputedStyleProperties::SetTextSpacingTrim(computed::TextSpacingTrim value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.SpacingTrim = value.Platform(); });
  }

  inline void ComputedStyleProperties::SetTextAutospace(computed::TextAutospace value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Autospace = ConvertToPlatform(value); });
  }

  inline void ComputedStyleProperties::SetFontSize(float size) noexcept
  {
    // size must be specifiedSize if Text Autosizing is enabled, but computedSize if text
    // zoom is enabled (if neither is enabled it's irrelevant as they're probably the same).

    krys_debug_assert(std::isfinite(size));
    if (!std::isfinite(size) || size < 0)
    {
      size = 0;
    }
    else
    {
      size = std::min(css::MaximumAllowedFontSize, size);
    }

    UpdateFontDescription(
      [&](FontCascadeDescription &font)
      {
        font.SpecifiedSize = size;
        font.SetComputedSize(size);
      });

    // Whenever the font size changes, letter-spacing and word-spacing, which are dependent on font-size, must
    // be re-synchronized.
    SynchronizeLetterSpacingWithFontCascade();
    SynchronizeWordSpacingWithFontCascade();
  }

  inline void ComputedStyleProperties::SetFontSizeAdjust(computed::FontSizeAdjust sizeAdjust) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.SizeAdjust = sizeAdjust.Platform(); });
  }

  inline void
    ComputedStyleProperties::SetFontOpticalSizing(computed::FontOpticalSizing opticalSizing) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.OpticalSizing = ConvertToPlatform(opticalSizing); });
  }

  inline void ComputedStyleProperties::SetFontFamily(computed::FontFamily families) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Families = families.TakePlatform(); });
  }

  inline void ComputedStyleProperties::SetFontFeatureSettings(computed::FontFeatureSettings settings) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.FeatureSettings = settings.TakePlatform(); });
  }

  inline void
    ComputedStyleProperties::SetFontVariationSettings(computed::FontVariationSettings settings) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.VariationSettings = settings.TakePlatform(); });
  }

  inline void ComputedStyleProperties::SetFontWeight(computed::FontWeight value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Selection.Weight = value.Platform(); });
  }

  inline void ComputedStyleProperties::SetFontWidth(computed::FontWidth value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Selection.Width = value.Platform(); });
  }

  inline void ComputedStyleProperties::SetFontStyle(computed::FontStyle style) noexcept
  {
    UpdateFontDescription(
      [&](FontCascadeDescription &font)
      {
        font.Selection.Slope = style.PlatformSlope();
        font.StyleAxis = style.PlatformAxis();
      });
  }

  inline void ComputedStyleProperties::SetFontPalette(computed::FontPalette value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Palette = value.TakePlatform(); });
  }

  inline void ComputedStyleProperties::SetFontKerning(computed::FontKerning value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.FontKerning = ConvertToPlatform(value); });
  }

  inline void
    ComputedStyleProperties::SetFontSynthesisSmallCaps(computed::FontSynthesisSmallCaps value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Synthesis.SmallCaps = ConvertToPlatform(value); });
  }

  inline void ComputedStyleProperties::SetFontSynthesisStyle(computed::FontSynthesisStyle value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Synthesis.Style = ConvertToPlatform(value); });
  }

  inline void ComputedStyleProperties::SetFontSynthesisWeight(computed::FontSynthesisWeight value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Synthesis.Weight = ConvertToPlatform(value); });
  }

  inline void
    ComputedStyleProperties::SetFontVariantAlternates(computed::FontVariantAlternates value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.Alternates = value.TakePlatform(); });
  }

  inline void ComputedStyleProperties::SetFontVariantCaps(computed::FontVariantCaps value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.Caps = ConvertToPlatform(value); });
  }

  inline void ComputedStyleProperties::SetFontVariantEastAsian(computed::FontVariantEastAsian value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.SetEastAsian(value.GetPlatform()); });
  }

  inline void ComputedStyleProperties::SetFontVariantEmoji(computed::FontVariantEmoji value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.Emoji = ConvertToPlatform(value); });
  }

  inline void ComputedStyleProperties::SetFontVariantLigatures(computed::FontVariantLigatures value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.SetLigatures(value.GetPlatform()); });
  }

  inline void ComputedStyleProperties::SetFontVariantNumeric(computed::FontVariantNumeric value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.SetNumeric(value.GetPlatform()); });
  }

  inline void ComputedStyleProperties::SetFontVariantPosition(computed::FontVariantPosition value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.Position = ConvertToPlatform(value); });
  }

  inline void ComputedStyleProperties::SetLocale(computed::ContentLanguage value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Locale = FontLocale {value.TakePlatform()}; });
  }

  inline void ComputedStyleProperties::SetTextRendering(computed::TextRendering value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.RenderingMode = ConvertToPlatform(value); });
  }
}
