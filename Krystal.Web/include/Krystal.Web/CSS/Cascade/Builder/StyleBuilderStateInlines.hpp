/**
 * Copyright (C) 2019-2023 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFamily.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFeatureSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontPalette.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSizeAdjust.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontStyle.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantAlternates.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantEastAsian.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantLigatures.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantNumeric.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariationSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontWeight.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontWidth.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/Text/Computed/ContentLanguage.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/CSS/Viewport/Computed/Zoom.hpp"

namespace krys::web::css
{
  inline void StyleBuilderState::SetTextOrientation(TextOrientation orientation) noexcept
  {
    _fontDirty |= _style.SetTextOrientation(orientation);
  }

  inline void StyleBuilderState::SetWritingMode(StyleWritingMode mode) noexcept
  {
    _fontDirty |= _style.SetWritingMode(mode);
  }

  inline void StyleBuilderState::SetZoom(computed::Zoom zoom) noexcept
  {
    _fontDirty |= _style.SetZoom(zoom);
  }

  inline void StyleBuilderState::SetUsedZoom(float zoom) noexcept
  {
    _fontDirty |= _style.SetUsedZoom(zoom);
  }

  inline const FontCascadeDescription &StyleBuilderState::ParentFontDescription() const noexcept
  {
    return ParentStyle().GetFontDescription();
  }

  inline const FontCascadeDescription &StyleBuilderState::GetFontDescription() const noexcept
  {
    return _style.GetFontDescription();
  }

  inline void StyleBuilderState::SetFontDescription(FontCascadeDescription description) noexcept
  {
    _fontDirty |= _style.SetFontDescriptionWithoutUpdate(krys::move(description));
  }

  template <typename TMember, typename TValue, typename... TUpdates>
  void StyleBuilderState::SetFontDescriptionMember(TMember member, TValue value, TUpdates... updates) noexcept
  {
    if (member(_style.GetFontDescription()) == value)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    member(fontCascade.MutableFontDescription()) = krys::move(value);
    ((fontCascade.*updates)(), ...);
  }

  inline void StyleBuilderState::SetFontDescriptionKeywordSizeFromIdentifier(KeywordId identifier) noexcept
  {
    if (_style.GetFontDescription().KeywordSizeAsIdentifier() == identifier)
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().SetKeywordSizeFromIdentifier(identifier);
  }

  inline void StyleBuilderState::SetFontDescriptionIsAbsoluteSize(bool isAbsoluteSize) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.IsAbsoluteSize; }, isAbsoluteSize);
  }

  inline void StyleBuilderState::SetFontDescriptionFontSize(computed::FontSize value) noexcept
  {
    float fontSize = value.Value.UnresolvedValue();
    if (_style.GetFontDescription().SpecifiedSize != fontSize)
    {
      _fontDirty = true;
      _style.MutableFontDescriptionWithoutUpdate().SpecifiedSize = fontSize;
    }

    auto computedSize = css::ComputedFontSizeFromSpecifiedSize(
      fontSize, _style.GetFontDescription().IsAbsoluteSize, UseSVGZoomRules(), &Style(), GetDocument());
    if (_style.GetFontDescription().ComputedSize != computedSize.Size
        || _style.GetFontDescription().UsedZoomFactor != computedSize.UsedZoomFactor)
    {
      _fontDirty = true;
      _style.MutableFontDescriptionWithoutUpdate().SetComputedSize(computedSize.Size,
                                                                   computedSize.UsedZoomFactor);
    }
  }

  inline void StyleBuilderState::SetFontDescriptionFamilies(computed::FontFamily families) noexcept
  {
    if (_style.GetFontDescription().Families == families.ToPlatform()
        && _style.GetFontDescription().IsSpecifiedFont == families.IsSpecifiedFont())
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Families = families.TakePlatform();
    fontCascade.MutableFontDescription().IsSpecifiedFont = families.IsSpecifiedFont();
    fontCascade.UpdateUseBackslashAsYenSymbol();
  }

  inline void StyleBuilderState::SetFontDescriptionFeatureSettings(
    computed::FontFeatureSettings featureSettings) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.FeatureSettings; },
                             featureSettings.TakePlatform(), &FontCascade::UpdateRequiresShaping);
  }

  inline void StyleBuilderState::SetFontDescriptionFontPalette(computed::FontPalette fontPalette) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Palette; }, fontPalette.TakePlatform());
  }

  inline void
    StyleBuilderState::SetFontDescriptionFontSizeAdjust(computed::FontSizeAdjust fontSizeAdjust) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.SizeAdjust; }, fontSizeAdjust.Platform());
  }

  inline void StyleBuilderState::SetFontDescriptionFontStyle(computed::FontStyle fontStyle) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Selection.Slope; },
                             fontStyle.PlatformSlope());
    SetFontDescriptionMember([](auto &font) -> auto & { return font.StyleAxis; }, fontStyle.PlatformAxis());
  }

  inline void StyleBuilderState::SetFontDescriptionFontSynthesisSmallCaps(
    computed::FontSynthesisSmallCaps smallCaps) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Synthesis.SmallCaps; },
                             ConvertToPlatform(smallCaps));
  }

  inline void
    StyleBuilderState::SetFontDescriptionFontSynthesisStyle(computed::FontSynthesisStyle style) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Synthesis.Style; },
                             ConvertToPlatform(style));
  }

  inline void
    StyleBuilderState::SetFontDescriptionFontSynthesisWeight(computed::FontSynthesisWeight weight) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Synthesis.Weight; },
                             ConvertToPlatform(weight));
  }

  inline void StyleBuilderState::SetFontDescriptionKerning(computed::FontKerning kerning) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.FontKerning; },
                             ConvertToPlatform(kerning), &FontCascade::UpdateEnableKerning);
  }

  inline void
    StyleBuilderState::SetFontDescriptionOpticalSizing(computed::FontOpticalSizing opticalSizing) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.OpticalSizing; },
                             ConvertToPlatform(opticalSizing));
  }

  inline void
    StyleBuilderState::SetFontDescriptionSpecifiedLocale(computed::ContentLanguage specifiedLocale) noexcept
  {
    if (_style.GetFontDescription().Locale.Specified() == specifiedLocale.GetPlatform())
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().Locale = FontLocale {specifiedLocale.TakePlatform()};
  }

  inline void
    StyleBuilderState::SetFontDescriptionTextAutospace(computed::TextAutospace textAutospace) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Autospace; },
                             ToPlatform<computed::TextAutospace> {}(textAutospace));
  }

  inline void
    StyleBuilderState::SetFontDescriptionTextRenderingMode(computed::TextRendering textRenderingMode) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.RenderingMode; },
                             ConvertToPlatform(textRenderingMode), &FontCascade::UpdateEnableKerning,
                             &FontCascade::UpdateRequiresShaping);
  }

  inline void
    StyleBuilderState::SetFontDescriptionTextSpacingTrim(computed::TextSpacingTrim textSpacingTrim) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.SpacingTrim; },
                             textSpacingTrim.Platform());
  }

  inline void StyleBuilderState::SetFontDescriptionVariantCaps(computed::FontVariantCaps caps) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.Caps; }, ConvertToPlatform(caps),
                             &FontCascade::UpdateRequiresShaping);
  }

  inline void StyleBuilderState::SetFontDescriptionVariantEmoji(computed::FontVariantEmoji emoji) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.Emoji; },
                             ConvertToPlatform(emoji), &FontCascade::UpdateRequiresShaping);
  }

  inline void
    StyleBuilderState::SetFontDescriptionVariantPosition(computed::FontVariantPosition position) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.Position; },
                             ConvertToPlatform(position), &FontCascade::UpdateRequiresShaping);
  }

  inline void StyleBuilderState::SetFontDescriptionVariationSettings(
    computed::FontVariationSettings variationSettings) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.VariationSettings; },
                             variationSettings.TakePlatform());
  }

  inline void StyleBuilderState::SetFontDescriptionWeight(computed::FontWeight weight) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Selection.Weight; }, weight.Platform());
  }

  inline void StyleBuilderState::SetFontDescriptionWidth(computed::FontWidth width) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Selection.Width; }, width.Platform());
  }

  inline void StyleBuilderState::SetFontDescriptionVariantAlternates(
    computed::FontVariantAlternates alternates) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.Alternates; },
                             alternates.TakePlatform(), &FontCascade::UpdateRequiresShaping);
  }

  inline void
    StyleBuilderState::SetFontDescriptionVariantEastAsian(computed::FontVariantEastAsian eastAsian) noexcept
  {
    const auto &platform = eastAsian.GetPlatform();
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.EastAsianVariant; },
                             platform.Variant, &FontCascade::UpdateRequiresShaping);
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.EastAsianWidth; },
                             platform.Width, &FontCascade::UpdateRequiresShaping);
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.EastAsianRuby; }, platform.Ruby,
                             &FontCascade::UpdateRequiresShaping);
  }

  inline void StyleBuilderState::SetFontDescriptionKeywordSize(uint32 keywordSize) noexcept
  {
    SetFontDescriptionMember([](auto &font) -> auto & { return font.KeywordSize; },
                             static_cast<uint8>(keywordSize));
  }

  inline void
    StyleBuilderState::SetFontDescriptionVariantLigatures(computed::FontVariantLigatures ligatures) noexcept
  {
    const auto &platform = ligatures.GetPlatform();
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.CommonLigatures; },
                             platform.Common, &FontCascade::UpdateRequiresShaping);
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.DiscretionaryLigatures; },
                             platform.Discretionary, &FontCascade::UpdateRequiresShaping);
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.HistoricalLigatures; },
                             platform.Historical, &FontCascade::UpdateRequiresShaping);
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.ContextualAlternates; },
                             platform.Contextual, &FontCascade::UpdateRequiresShaping);
  }

  inline void
    StyleBuilderState::SetFontDescriptionVariantNumeric(computed::FontVariantNumeric numeric) noexcept
  {
    const auto &platform = numeric.GetPlatform();
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.NumericFigure; },
                             platform.Figure, &FontCascade::UpdateRequiresShaping);
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.NumericSpacing; },
                             platform.Spacing, &FontCascade::UpdateRequiresShaping);
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.NumericFraction; },
                             platform.Fraction, &FontCascade::UpdateRequiresShaping);
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.NumericOrdinal; },
                             platform.Ordinal, &FontCascade::UpdateRequiresShaping);
    SetFontDescriptionMember([](auto &font) -> auto & { return font.Variants.NumericSlashedZero; },
                             platform.SlashedZero, &FontCascade::UpdateRequiresShaping);
  }
}
