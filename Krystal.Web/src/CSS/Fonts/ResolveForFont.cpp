/*
 * Copyright (C) 2013 Google Inc. All rights reserved.
 * Copyright (C) 2014-2017 Apple Inc. All rights reserved.
 * Copyright (C) 2020 Metrological Group B.V.
 * Copyright (C) 2020 Igalia S.L.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials provided
 *    with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Fonts/ResolveForFont.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantCaps.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/Fonts/FontSelectionValueInlines.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/Fonts/FontsParsing.hpp"
#include "Krystal.Web/CSS/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthResolution.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include <algorithm>

namespace krys::web::css
{
  static FontSelectionValue
    FontWeightFromUnresolvedFontWeight(const parse_property::UnresolvedFontWeight &unresolvedWeight,
                                       const FontCascadeDescription &fontDescription) noexcept
  {
    return krys::SwitchOn(
      unresolvedWeight,
      [&](KeywordId ident)
      {
        switch (ident)
        {
          case KeywordId::Normal: return NormalWeightValue();
          case KeywordId::Bold:   return BoldWeightValue();
          case KeywordId::Bolder:
            return FontCascadeDescription::BolderWeight(fontDescription.Selection.Weight);
          case KeywordId::Lighter:
            return FontCascadeDescription::LighterWeight(fontDescription.Selection.Weight);
          default: break;
        }
        krys_debug_assert(false);
        return NormalWeightValue();
      },
      [&](const parse_property::UnresolvedFontWeightNumber &weight)
      {
        // FIXME: Figure out correct behavior when conversion data is required.
        if (css::RequiresConversionData(weight))
        {
          return NormalWeightValue();
        }
        return FontSelectionValue::ClampFloat(
          static_cast<float>(ToComputed(weight, NoConversionDataRequiredTag {}).Value));
      });
  }

  static FontSelectionValue
    FontWidthFromUnresolvedFontWidth(const parse_property::UnresolvedFontWidth &unresolvedWidth) noexcept
  {
    return krys::SwitchOn(
      unresolvedWidth,
      [&](KeywordId ident)
      {
        if (auto value = FontWidthValue(ident))
        {
          return *value;
        }
        return NormalWidthValue();
      },
      [&](const parse_property::UnresolvedFontWidthPercentage &percentage)
      {
        // FIXME: Figure out correct behavior when conversion data is required.
        if (css::RequiresConversionData(percentage))
        {
          return NormalWidthValue();
        }
        return FontSelectionValue::ClampFloat(
          static_cast<float>(ToComputed(percentage, NoConversionDataRequiredTag {}).Value));
      });
  }

  namespace
  {
    struct ResolvedFontStyle
    {
      Maybe<FontSelectionValue> Slope;
      FontStyleAxis Axis;
    };
  }

  static ResolvedFontStyle
    FontStyleFromUnresolvedFontStyle(const parse_property::UnresolvedFontStyle &unresolvedStyle) noexcept
  {
    // Font style applied in the same way as BuilderConverter::ConvertFontStyleFromValue
    return krys::SwitchOn(
      unresolvedStyle,
      [](KeywordId ident) -> ResolvedFontStyle
      {
        switch (ident)
        {
          case KeywordId::Normal:  return {.Slope = null, .Axis = FontStyleAxis::slnt};
          case KeywordId::Italic:  return {.Slope = ItalicValue(), .Axis = FontStyleAxis::ital};
          case KeywordId::Oblique: return {.Slope = FontSelectionValue(0.0f), .Axis = FontStyleAxis::slnt};
          default:                 break;
        }

        krys_debug_assert(false);
        return {.Slope = null, .Axis = FontStyleAxis::slnt};
      },
      [](const parse_property::UnresolvedFontStyleObliqueAngle &angle) -> ResolvedFontStyle
      {
        // FIXME: Figure out correct behavior when conversion data is required.
        if (css::RequiresConversionData(angle))
        {
          return {.Slope = null, .Axis = FontStyleAxis::slnt};
        }

        return {.Slope = FontSelectionValue::ClampFloat(
                  static_cast<float>(ToComputed(angle, NoConversionDataRequiredTag {}).Value)),
                .Axis = FontStyleAxis::slnt};
      });
  }

  namespace
  {
    struct ResolvedFontSize
    {
      float Size;
      KeywordId Keyword;
    };
  }

  static ResolvedFontSize
    FontSizeFromUnresolvedFontSize(const parse_property::UnresolvedFontSize &unresolvedSize, float parentSize,
                                   const FontCascadeDescription &fontDescription, Document &document) noexcept
  {
    return krys::SwitchOn(
      unresolvedSize,
      [&](KeywordId ident) -> ResolvedFontSize
      {
        switch (ident)
        {
          case KeywordId::XxSmall:
          case KeywordId::XSmall:
          case KeywordId::Small:
          case KeywordId::Medium:
          case KeywordId::Large:
          case KeywordId::XLarge:
          case KeywordId::XxLarge:
          case KeywordId::XxxLarge:
            return {.Size = FontSizeForKeyword(ToUnderlying(ident), fontDescription.UseFixedDefaultSize(),
                                               document.GetSettings().Values),
                    .Keyword = ident};

          // As the style builder resolves them (StyleBuilderCustom::LargerFontSize and SmallerFontSize).
          case KeywordId::Larger:  return {.Size = parentSize * 1.2f, .Keyword = KeywordId::Invalid};

          case KeywordId::Smaller: return {.Size = parentSize / 1.2f, .Keyword = KeywordId::Invalid};

          case KeywordId::Math:    return {.Size = 0.0f, .Keyword = KeywordId::Invalid};

          default:                 break;
        }

        krys_debug_assert(false);
        return {.Size = 0.0f, .Keyword = KeywordId::Invalid};
      },
      [&](const specified::LengthPercentage<NonNegative> &lengthPercentage) -> ResolvedFontSize
      {
        // FIXME: Figure out correct behavior when conversion data is required.
        if (css::RequiresConversionData(lengthPercentage) && css::IsUnevaluatedCalc(lengthPercentage))
        {
          return {.Size = 0.0f, .Keyword = KeywordId::Invalid};
        }
        if (auto literal = lengthPercentage.GetLiteral())
        {
          return css::SwitchOnUnitType(
            literal->Unit,
            [&](PercentageUnit) -> ResolvedFontSize
            {
              return {.Size = parentSize * static_cast<float>(literal->Value) / 100.0f,
                      .Keyword = KeywordId::Invalid};
            },
            [&](LengthUnit lengthUnit) -> ResolvedFontSize
            {
              auto fontCascade = FontCascade(FontCascadeDescription(fontDescription));
              fontCascade.Update(ShareRefPtr(&document.GetFontSelector()));

              // FIXME: Passing null for the RenderView parameter means that vw and vh units will evaluate to
              //        zero and vmin and vmax units will evaluate as if they were px units.
              return {
                .Size = static_cast<float>(ComputeUnzoomedNonCalcLengthDouble(
                  literal->Value, lengthUnit, PropertyId::FontSize, &fontCascade, document.GetRenderView())),
                .Keyword = KeywordId::Invalid};
            });
        }
        return {.Size = css::ToUsed<float>(ToComputed(lengthPercentage, NoConversionDataRequiredTag {}),
                                           parentSize, ZoomFactor {1.0f, 1.0f}),
                .Keyword = KeywordId::Invalid};
      });
  }

  namespace
  {
    struct ResolvedFontFamily
    {
      List<StringAtom> Family;
      bool IsSpecifiedFont;
    };
  }

  static ResolvedFontFamily
    FontFamilyFromUnresolvedFontFamily(const parse_property::UnresolvedFontFamily &unresolvedFamily) noexcept
  {
    bool isFirstFont = true;
    bool isSpecifiedFont = false;

    List<StringAtom> families;
    for (const auto &item : unresolvedFamily)
    {
      auto [family, isGenericFamily] = krys::SwitchOn(
        item,
        [&](KeywordId ident) -> std::pair<StringAtom, bool>
        {
          // FIXME: Treat system-ui like other generic font families
          if (ident == KeywordId::SystemUi)
          {
            return {generic_font_family_names::SystemUiFamily(), true};
          }
          return {generic_font_family_names::FamilyName(parse_property::GenericFontFamilyIndex(ident)), true};
        },
        [&](const CSSOMStringAtom &familyString) -> std::pair<StringAtom, bool>
        { return {familyString, false}; });

      if (family.View().empty())
      {
        continue;
      }

      if (isFirstFont)
      {
        isSpecifiedFont = !isGenericFamily;
        isFirstFont = false;
      }
      families.push_back(krys::move(family));
    }

    return {.Family = krys::move(families), .IsSpecifiedFont = isSpecifiedFont};
  }

  // MARK: - Unresolved Font Shorthand Resolution

  Maybe<FontCascade> ResolveForUnresolvedFont(const parse_property::UnresolvedFont &unresolvedFont,
                                              FontCascadeDescription &&fontDescription,
                                              Document &document) noexcept
  {
    // Map the font property longhands into the style.
    float parentSize = fontDescription.SpecifiedSize;

    // Font family applied in the same way as StyleBuilderCustom::ApplyValueFontFamily
    // Before mapping in a new font-family property, we should reset the generic family.
    bool oldFamilyUsedFixedDefaultSize = fontDescription.UseFixedDefaultSize();

    auto resolvedFamily = FontFamilyFromUnresolvedFontFamily(unresolvedFont.Family);
    if (resolvedFamily.Family.empty())
    {
      return null;
    }
    fontDescription.Families = krys::move(resolvedFamily.Family);
    fontDescription.IsSpecifiedFont = resolvedFamily.IsSpecifiedFont;

    const auto &settings = document.GetSettings().Values;
    if (fontDescription.UseFixedDefaultSize() != oldFamilyUsedFixedDefaultSize)
    {
      if (auto sizeIdentifier = fontDescription.KeywordSizeAsIdentifier();
          sizeIdentifier != KeywordId::Invalid)
      {
        auto size =
          FontSizeForKeyword(ToUnderlying(sizeIdentifier), !oldFamilyUsedFixedDefaultSize, settings);
        fontDescription.SpecifiedSize = size;
        fontDescription.SetComputedSize(ComputedFontSizeFromSpecifiedSize(
          size, fontDescription.IsAbsoluteSize, 1.0f, MinimumFontSizeRule::None, settings));
      }
    }

    auto resolvedFontStyle = FontStyleFromUnresolvedFontStyle(unresolvedFont.Style);
    fontDescription.Selection.Slope = resolvedFontStyle.Slope;
    fontDescription.StyleAxis = resolvedFontStyle.Axis;

    fontDescription.Variants.Caps =
      css::ConvertToPlatform(*css::FromKeywordId<css::computed::FontVariantCaps>(unresolvedFont.VariantCaps));

    fontDescription.Selection.Weight =
      FontWeightFromUnresolvedFontWeight(unresolvedFont.Weight, fontDescription);

    fontDescription.Selection.Width = FontWidthFromUnresolvedFontWidth(unresolvedFont.Width);

    auto resolvedSize =
      FontSizeFromUnresolvedFontSize(unresolvedFont.Size, parentSize, fontDescription, document);
    fontDescription.SetKeywordSizeFromIdentifier(resolvedSize.Keyword);
    if (resolvedSize.Size > 0)
    {
      fontDescription.SpecifiedSize = resolvedSize.Size;
      fontDescription.SetComputedSize(resolvedSize.Size);
    }

    // As there is no line-height on FontCascade, there's no need to resolve it, even
    // though there is line-height information on css::parse_property::UnresolvedFont.

    auto fontCascade = FontCascade(krys::move(fontDescription));
    fontCascade.Update(ShareRefPtr(&document.GetFontSelector()));
    return fontCascade;
  }
}
