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

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontFamily.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontFeatureSettings.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontPalette.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontSizeAdjust.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontStyle.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantAlternates.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantEastAsian.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantLigatures.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantNumeric.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariationSettings.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontWeight.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontWidth.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/ContentLanguage.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/Css/Modules/Viewport/Computed/Zoom.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

namespace krys::web::style
{
  inline void BuilderState::SetTextOrientation(TextOrientation orientation) noexcept
  {
    _fontDirty |= _style.SetTextOrientation(orientation);
  }

  inline void BuilderState::SetWritingMode(StyleWritingMode mode) noexcept
  {
    _fontDirty |= _style.SetWritingMode(mode);
  }

  inline void BuilderState::SetZoom(css::computed::Zoom zoom) noexcept
  {
    _fontDirty |= _style.SetZoom(zoom);
  }

  inline void BuilderState::SetUsedZoom(float zoom) noexcept
  {
    _fontDirty |= _style.SetUsedZoom(zoom);
  }

  inline const FontCascadeDescription &BuilderState::ParentFontDescription() const noexcept
  {
    return ParentStyle().GetFontDescription();
  }

  inline const FontCascadeDescription &BuilderState::GetFontDescription() const noexcept
  {
    return _style.GetFontDescription();
  }

  inline void BuilderState::SetFontDescription(FontCascadeDescription &&description) noexcept
  {
    _fontDirty |= _style.SetFontDescriptionWithoutUpdate(krys::move(description));
  }

  inline void BuilderState::SetFontDescriptionKeywordSizeFromIdentifier(css::ValueId identifier) noexcept
  {
    if (_style.GetFontDescription().KeywordSizeAsIdentifier() == identifier)
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().SetKeywordSizeFromIdentifier(identifier);
  }

  inline void BuilderState::SetFontDescriptionIsAbsoluteSize(bool isAbsoluteSize) noexcept
  {
    if (_style.GetFontDescription().IsAbsoluteSize == isAbsoluteSize)
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().IsAbsoluteSize = isAbsoluteSize;
  }

  inline void BuilderState::SetFontDescriptionFontSize(float fontSize) noexcept
  {
    if (_style.GetFontDescription().SpecifiedSize != fontSize)
    {
      _fontDirty = true;
      _style.MutableFontDescriptionWithoutUpdate().SpecifiedSize = fontSize;
    }

    auto computedSize = style::ComputedFontSizeFromSpecifiedSize(
      fontSize, _style.GetFontDescription().IsAbsoluteSize, UseSVGZoomRules(), &Style(), GetDocument());
    if (_style.GetFontDescription().ComputedSize != computedSize.Size
        || _style.GetFontDescription().UsedZoomFactor != computedSize.UsedZoomFactor)
    {
      _fontDirty = true;
      _style.MutableFontDescriptionWithoutUpdate().SetComputedSize(computedSize.Size,
                                                                   computedSize.UsedZoomFactor);
    }
  }

  inline void BuilderState::SetFontDescriptionFamilies(css::computed::FontFamilies families) noexcept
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

  inline void BuilderState::SetFontDescriptionFeatureSettings(
    css::computed::FontFeatureSettings featureSettings) noexcept
  {
    if (_style.GetFontDescription().FeatureSettings == featureSettings.Platform())
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().FeatureSettings = featureSettings.TakePlatform();
    fontCascade.UpdateRequiresShaping();
  }

  inline void
    BuilderState::SetFontDescriptionFontPalette(const css::computed::FontPalette &fontPalette) noexcept
  {
    if (_style.GetFontDescription().Palette == fontPalette.Platform())
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().Palette = fontPalette.Platform();
  }

  inline void
    BuilderState::SetFontDescriptionFontSizeAdjust(css::computed::FontSizeAdjust fontSizeAdjust) noexcept
  {
    if (_style.GetFontDescription().SizeAdjust == fontSizeAdjust.Platform())
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().SizeAdjust = fontSizeAdjust.Platform();
  }

  inline void BuilderState::SetFontDescriptionFontStyle(css::computed::FontStyle fontStyle) noexcept
  {
    auto &description = _style.GetFontDescription();
    if (description.Selection.Slope == fontStyle.PlatformSlope()
        && description.StyleAxis == fontStyle.PlatformAxis())
    {
      return;
    }

    _fontDirty = true;
    auto &mutableDescription = _style.MutableFontDescriptionWithoutUpdate();
    mutableDescription.Selection.Slope = fontStyle.PlatformSlope();
    mutableDescription.StyleAxis = fontStyle.PlatformAxis();
  }

  inline void BuilderState::SetFontDescriptionFontSynthesisSmallCaps(
    FontSynthesisLonghandValue fontSynthesisSmallCaps) noexcept
  {
    if (_style.GetFontDescription().Synthesis.SmallCaps == fontSynthesisSmallCaps)
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().Synthesis.SmallCaps = krys::move(fontSynthesisSmallCaps);
  }

  inline void
    BuilderState::SetFontDescriptionFontSynthesisStyle(FontSynthesisLonghandValue fontSynthesisStyle) noexcept
  {
    if (_style.GetFontDescription().Synthesis.Style == fontSynthesisStyle)
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().Synthesis.Style = fontSynthesisStyle;
  }

  inline void BuilderState::SetFontDescriptionFontSynthesisWeight(
    FontSynthesisLonghandValue fontSynthesisWeight) noexcept
  {
    if (_style.GetFontDescription().Synthesis.Weight == fontSynthesisWeight)
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().Synthesis.Weight = fontSynthesisWeight;
  }

  inline void BuilderState::SetFontDescriptionKerning(Kerning kerning) noexcept
  {
    if (_style.GetFontDescription().FontKerning == kerning)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().FontKerning = kerning;
    fontCascade.UpdateEnableKerning();
  }

  inline void BuilderState::SetFontDescriptionOpticalSizing(FontOpticalSizing opticalSizing) noexcept
  {
    if (_style.GetFontDescription().OpticalSizing == opticalSizing)
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().OpticalSizing = opticalSizing;
  }

  inline void
    BuilderState::SetFontDescriptionSpecifiedLocale(css::computed::ContentLanguage specifiedLocale) noexcept
  {
    if (_style.GetFontDescription().Locale.Specified() == specifiedLocale.GetPlatform())
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().Locale = FontLocale {specifiedLocale.TakePlatform()};
  }

  inline void
    BuilderState::SetFontDescriptionTextAutospace(css::computed::TextAutospace textAutospace) noexcept
  {
    if (_style.GetFontDescription().Autospace == ToPlatform<css::computed::TextAutospace> {}(textAutospace))
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().Autospace =
      ToPlatform<css::computed::TextAutospace> {}(textAutospace);
  }

  inline void BuilderState::SetFontDescriptionTextRenderingMode(TextRenderingMode textRenderingMode) noexcept
  {
    if (_style.GetFontDescription().RenderingMode == textRenderingMode)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().RenderingMode = textRenderingMode;
    fontCascade.UpdateEnableKerning();
    fontCascade.UpdateRequiresShaping();
  }

  inline void
    BuilderState::SetFontDescriptionTextSpacingTrim(css::computed::TextSpacingTrim textSpacingTrim) noexcept
  {
    if (_style.GetFontDescription().SpacingTrim == textSpacingTrim.Platform())
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().SpacingTrim = textSpacingTrim.Platform();
  }

  inline void BuilderState::SetFontDescriptionVariantCaps(FontVariantCaps variantCaps) noexcept
  {
    if (_style.GetFontDescription().Variants.Caps == variantCaps)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.Caps = variantCaps;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantEmoji(FontVariantEmoji variantEmoji) noexcept
  {
    if (_style.GetFontDescription().Variants.Emoji == variantEmoji)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.Emoji = variantEmoji;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantPosition(FontVariantPosition variantPosition) noexcept
  {
    if (_style.GetFontDescription().Variants.Position == variantPosition)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.Position = variantPosition;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariationSettings(
    css::computed::FontVariationSettings variationSettings) noexcept
  {
    if (_style.GetFontDescription().VariationSettings == variationSettings.Platform())
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().VariationSettings = variationSettings.TakePlatform();
  }

  inline void BuilderState::SetFontDescriptionWeight(css::computed::FontWeight weight) noexcept
  {
    if (_style.GetFontDescription().Selection.Weight == weight.Platform())
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().Selection.Weight = weight.Platform();
  }

  inline void BuilderState::SetFontDescriptionWidth(css::computed::FontWidth width) noexcept
  {
    if (_style.GetFontDescription().Selection.Width == width.Platform())
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().Selection.Width = width.Platform();
  }

  inline void BuilderState::SetFontDescriptionVariantAlternates(
    css::computed::FontVariantAlternates variantAlternates) noexcept
  {
    if (_style.GetFontDescription().Variants.Alternates == variantAlternates.GetPlatform())
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.Alternates = variantAlternates.TakePlatform();
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantEastAsian(
    css::computed::FontVariantEastAsian variantEastAsian) noexcept
  {
    SetFontDescriptionVariantEastAsianVariant(variantEastAsian.GetPlatform().Variant);
    SetFontDescriptionVariantEastAsianWidth(variantEastAsian.GetPlatform().Width);
    SetFontDescriptionVariantEastAsianRuby(variantEastAsian.GetPlatform().Ruby);
  }

  inline void BuilderState::SetFontDescriptionVariantEastAsianVariant(
    FontVariantEastAsianVariant variantEastAsianVariant) noexcept
  {
    if (_style.GetFontDescription().Variants.EastAsianVariant == variantEastAsianVariant)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.EastAsianVariant = variantEastAsianVariant;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantEastAsianWidth(
    FontVariantEastAsianWidth variantEastAsianWidth) noexcept
  {
    if (_style.GetFontDescription().Variants.EastAsianWidth == variantEastAsianWidth)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.EastAsianWidth = variantEastAsianWidth;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantEastAsianRuby(
    FontVariantEastAsianRuby variantEastAsianRuby) noexcept
  {
    if (_style.GetFontDescription().Variants.EastAsianRuby == variantEastAsianRuby)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.EastAsianRuby = variantEastAsianRuby;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionKeywordSize(uint32 keywordSize) noexcept
  {
    if (_style.GetFontDescription().KeywordSize == keywordSize)
    {
      return;
    }

    _fontDirty = true;
    _style.MutableFontDescriptionWithoutUpdate().KeywordSize = static_cast<uint8>(keywordSize);
  }

  inline void BuilderState::SetFontDescriptionVariantLigatures(
    css::computed::FontVariantLigatures variantLigatures) noexcept
  {
    SetFontDescriptionVariantCommonLigatures(variantLigatures.GetPlatform().Common);
    SetFontDescriptionVariantDiscretionaryLigatures(variantLigatures.GetPlatform().Discretionary);
    SetFontDescriptionVariantHistoricalLigatures(variantLigatures.GetPlatform().Historical);
    SetFontDescriptionVariantContextualAlternates(variantLigatures.GetPlatform().Contextual);
  }

  inline void BuilderState::SetFontDescriptionVariantCommonLigatures(
    web::FontVariantLigatures variantCommonLigatures) noexcept
  {
    if (_style.GetFontDescription().Variants.CommonLigatures == variantCommonLigatures)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.CommonLigatures = variantCommonLigatures;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantDiscretionaryLigatures(
    web::FontVariantLigatures variantDiscretionaryLigatures) noexcept
  {
    if (_style.GetFontDescription().Variants.DiscretionaryLigatures == variantDiscretionaryLigatures)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.DiscretionaryLigatures = variantDiscretionaryLigatures;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantHistoricalLigatures(
    web::FontVariantLigatures variantHistoricalLigatures) noexcept
  {
    if (_style.GetFontDescription().Variants.HistoricalLigatures == variantHistoricalLigatures)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.HistoricalLigatures = variantHistoricalLigatures;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantContextualAlternates(
    web::FontVariantLigatures variantContextualAlternates) noexcept
  {
    if (_style.GetFontDescription().Variants.ContextualAlternates == variantContextualAlternates)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.ContextualAlternates = variantContextualAlternates;
    fontCascade.UpdateRequiresShaping();
  }

  inline void
    BuilderState::SetFontDescriptionVariantNumeric(css::computed::FontVariantNumeric variantNumeric) noexcept
  {
    SetFontDescriptionVariantNumericFigure(variantNumeric.GetPlatform().Figure);
    SetFontDescriptionVariantNumericSpacing(variantNumeric.GetPlatform().Spacing);
    SetFontDescriptionVariantNumericFraction(variantNumeric.GetPlatform().Fraction);
    SetFontDescriptionVariantNumericOrdinal(variantNumeric.GetPlatform().Ordinal);
    SetFontDescriptionVariantNumericSlashedZero(variantNumeric.GetPlatform().SlashedZero);
  }

  inline void BuilderState::SetFontDescriptionVariantNumericFigure(
    FontVariantNumericFigure variantNumericFigure) noexcept
  {
    if (_style.GetFontDescription().Variants.NumericFigure == variantNumericFigure)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.NumericFigure = variantNumericFigure;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantNumericSpacing(
    FontVariantNumericSpacing variantNumericSpacing) noexcept
  {
    if (_style.GetFontDescription().Variants.NumericSpacing == variantNumericSpacing)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.NumericSpacing = variantNumericSpacing;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantNumericFraction(
    FontVariantNumericFraction variantNumericFraction) noexcept
  {
    if (_style.GetFontDescription().Variants.NumericFraction == variantNumericFraction)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.NumericFraction = variantNumericFraction;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantNumericOrdinal(
    FontVariantNumericOrdinal variantNumericOrdinal) noexcept
  {
    if (_style.GetFontDescription().Variants.NumericOrdinal == variantNumericOrdinal)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.NumericOrdinal = variantNumericOrdinal;
    fontCascade.UpdateRequiresShaping();
  }

  inline void BuilderState::SetFontDescriptionVariantNumericSlashedZero(
    FontVariantNumericSlashedZero variantNumericSlashedZero) noexcept
  {
    if (_style.GetFontDescription().Variants.NumericSlashedZero == variantNumericSlashedZero)
    {
      return;
    }

    _fontDirty = true;
    auto &fontCascade = _style.MutableFontCascadeWithoutUpdate();
    fontCascade.MutableFontDescription().Variants.NumericSlashedZero = variantNumericSlashedZero;
    fontCascade.UpdateRequiresShaping();
  }
}
