/*
 * Copyright (C) 2021 Metrological Group B.V.
 * Copyright (C) 2021 Igalia S.L.
 * Copyright (C) 2023-2024 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFaceSources.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFaceStyle.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFaceWeight.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFaceWidth.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFeatureSettings.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontPalette.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontPaletteFamilies.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariantAlternates.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariationSettings.hpp"
#include "Krystal.Web/Css/Fonts/Specified/UnicodeRanges.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Graphics/Fonts/SystemFonts.hpp"

namespace krys::web::css::specified
{
  struct FontFamilyName;
  struct FontSizeAdjust;
  struct FontVariantEastAsian;
  struct FontVariantLigatures;
  struct FontVariantNumeric;
  struct OverrideColors;
}

namespace krys::web
{
  class Document;
}

namespace krys::web::css
{
  class PropertyShorthand;
  struct ShorthandResult;
  enum class ParserMode : uint8;
  class TokenRange;

  enum class FontTechnology : uint8;

  struct ParserContext;
  struct PropertyParserState;

  namespace generic_font_family_names
  {
    enum class FamilyNamesIndex : uint8;
  }

  namespace parse_property
  {
    // MARK: - Font

    // normal | italic | oblique <angle [-90deg,90deg]>?
    using UnresolvedFontStyleObliqueAngle = css::specified::Angle<NumericRange {-90, 90}>;
    using UnresolvedFontStyle = Variant<ValueId, UnresolvedFontStyleObliqueAngle>;

    // normal | small-caps
    using UnresolvedFontVariantCaps = ValueId;

    // normal | bold | bolder | lighter | <number [1,1000]>
    using UnresolvedFontWeightNumber = css::specified::Number<NumericRange {1, 1'000}>;
    using UnresolvedFontWeight = Variant<ValueId, UnresolvedFontWeightNumber>;

    // normal | <percentage [0,∞]> | ultra-condensed | extra-condensed | condensed | semi-condensed |
    // semi-expanded | expanded | extra-expanded | ultra-expanded
    using UnresolvedFontWidthPercentage = css::specified::Percentage<NonNegative>;
    using UnresolvedFontWidth = Variant<ValueId, UnresolvedFontWidthPercentage>;

    // <absolute-size> | <relative-size> | <length-percentage [0,∞]>
    using UnresolvedFontSize = Variant<ValueId, css::specified::LengthPercentage<NonNegative>>;

    // normal | <number [0,∞]> | <length-percentage [0,∞]>
    using UnresolvedFontLineHeight =
      Variant<ValueId, css::specified::Number<NonNegative>, css::specified::LengthPercentage<NonNegative>>;

    // [ <family-name> | <generic-family> ]#
    using UnresolvedFontFamilyName = Variant<ValueId, CSSOMStringAtom>;
    using UnresolvedFontFamily = List<UnresolvedFontFamilyName>;

    struct UnresolvedFont
    {
      UnresolvedFontStyle Style;
      UnresolvedFontVariantCaps VariantCaps;
      UnresolvedFontWeight Weight;
      UnresolvedFontWidth Width;
      UnresolvedFontSize Size;
      UnresolvedFontLineHeight LineHeight;
      UnresolvedFontFamily Family;
    };

    // MARK: 'font' (shorthand)
    // https://drafts.csswg.org/css-fonts-4/#font-prop
    KRYS_NODISCARD Maybe<UnresolvedFont> ConsumeUnresolvedFont(TokenRange &tokens,
                                                               PropertyParserState &state) noexcept;

    /// @brief Parses @p string as a `font` shorthand, in @p document's parser mode unless
    /// @p parserModeOverride gives one; empty if it isn't one (`inherit` and `initial` aren't).
    /// @note What the canvas 2D context's `font` is set with.
    KRYS_NODISCARD Maybe<UnresolvedFont>
      ParseUnresolvedFont(const CSSOMString &string, const Document &document,
                          Maybe<ParserMode> parserModeOverride = {}) noexcept;

    // MARK: 'font-style'
    // https://drafts.csswg.org/css-fonts-4/#font-style-prop
    KRYS_NODISCARD Maybe<css::specified::FontStyle> ConsumeFontStyle(TokenRange &tokens,
                                                                     PropertyParserState &state) noexcept;

    // MARK: 'font-family'
    // https://drafts.csswg.org/css-fonts-4/#font-family-prop
    KRYS_NODISCARD Maybe<css::specified::FontFamilies> ConsumeFontFamily(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept;

    // Sub-production of 'font-family': <generic-family>
    // https://drafts.csswg.org/css-fonts-4/#generic-family-name-syntax
    KRYS_NODISCARD CSSOMStringAtom GenericFontFamily(ValueId ident) noexcept;

    KRYS_NODISCARD generic_font_family_names::FamilyNamesIndex GenericFontFamilyIndex(ValueId ident) noexcept;

    // MARK: 'font-size-adjust'
    // https://drafts.csswg.org/css-fonts-4/#font-size-adjust-prop
    KRYS_NODISCARD Maybe<css::specified::FontSizeAdjust>
      ConsumeFontSizeAdjust(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: - @font-face descriptor consumers

    // There are no string parsers for the `FontFace` interface, as there's no CSS Font Loading API (see
    // DIFFERENCES.md): descriptors come only from `@font-face` rules.

    // MARK: @font-face 'src'
    // https://drafts.csswg.org/css-fonts-4/#src-desc
    KRYS_NODISCARD Maybe<css::specified::FontFaceSources>
      ConsumeFontFaceSrc(TokenRange &tokens, PropertyParserState &state) noexcept;

    // Sub-production of 'src: <font-tech>
    // https://drafts.csswg.org/css-fonts-4/#font-tech-values
    KRYS_NODISCARD List<FontTechnology> ConsumeFontTech(TokenRange &tokens, PropertyParserState &state,
                                                        bool singleValue = false) noexcept;

    // Sub-production of 'src': <font-format>
    // https://drafts.csswg.org/css-fonts-4/#font-format-values
    KRYS_NODISCARD Maybe<CSSOMString> ConsumeFontFormat(TokenRange &tokens, PropertyParserState &state,
                                                        bool rejectStringValues = false) noexcept;

    // MARK: @font-face 'font-family'
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-family
    KRYS_NODISCARD Maybe<css::specified::FontFamilyName>
      ConsumeFontFaceFontFamily(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: @font-face 'font-weight'
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-weight
    KRYS_NODISCARD Maybe<css::specified::FontFaceWeight>
      ConsumeFontFaceFontWeight(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: @font-face 'font-width'
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-width
    KRYS_NODISCARD Maybe<css::specified::FontFaceWidth>
      ConsumeFontFaceFontWidth(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: @font-face 'unicode-range'
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-unicode-range
    KRYS_NODISCARD Maybe<css::specified::UnicodeRanges>
      ConsumeFontFaceUnicodeRange(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: @font-palette-values 'font-family'
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-font-family
    KRYS_NODISCARD Maybe<css::specified::FontPaletteFamilies>
      ConsumeFontPaletteValuesFontFamily(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: @font-face 'font-style'
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-style
    KRYS_NODISCARD Maybe<css::specified::FontFaceStyle>
      ConsumeFontFaceFontStyle(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: 'font-feature-settings', and @font-face's
    // https://drafts.csswg.org/css-fonts-4/#font-feature-settings-prop
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-feature-settings
    KRYS_NODISCARD Maybe<css::specified::FontFeatureSettings>
      ConsumeFontFeatureSettings(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: 'font-variation-settings'
    // https://drafts.csswg.org/css-fonts-4/#font-variation-settings-def
    KRYS_NODISCARD Maybe<css::specified::FontVariationSettings>
      ConsumeFontVariationSettings(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: 'font-palette'
    // https://drafts.csswg.org/css-fonts-4/#font-palette-prop
    KRYS_NODISCARD Maybe<css::specified::FontPalette> ConsumeFontPalette(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept;

    // MARK: 'font-variant-alternates'
    // https://drafts.csswg.org/css-fonts-4/#font-variant-alternates-prop
    KRYS_NODISCARD Maybe<css::specified::FontVariantAlternates>
      ConsumeFontVariantAlternates(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: - @font-feature-values descriptor consumers

    // MARK: @font-feature-values 'prelude family name list'
    // https://drafts.csswg.org/css-fonts-4/#font-feature-values-syntax
    KRYS_NODISCARD List<CSSOMStringAtom>
      ConsumeFontFeatureValuesPreludeFamilyNameList(TokenRange &tokens, const ParserContext &) noexcept;

    // Template and inline implementations are at the bottom of the file for readability.

    KRYS_NODISCARD constexpr bool IsSystemFontShorthand(ValueId valueId) noexcept
    {
      // This needs to stay in sync with SystemFontKeyword.
      static_assert(ToUnderlying(ValueId::StatusBar) - ToUnderlying(ValueId::Caption)
                    == ToUnderlying(SystemFontKeyword::StatusBar));
      return valueId >= ValueId::Caption && valueId <= ValueId::StatusBar;
    }

    KRYS_NODISCARD constexpr SystemFontKeyword LowerFontShorthand(ValueId valueId) noexcept
    {
      // This needs to stay in sync with SystemFontKeyword.
      krys_debug_assert(IsSystemFontShorthand(valueId));
      return static_cast<SystemFontKeyword>(ToUnderlying(valueId) - ToUnderlying(ValueId::Caption));
    }

    /// @brief Parses the `font` shorthand into its longhands.
    // https://drafts.csswg.org/css-fonts-4/#propdef-font
    KRYS_NODISCARD bool ConsumeFontShorthand(TokenRange &tokens, PropertyParserState &state,
                                             const PropertyShorthand &shorthand,
                                             ShorthandResult &result) noexcept;

    /// @brief Parses the `font-variant` shorthand into its longhands.
    // https://drafts.csswg.org/css-fonts-4/#propdef-font-variant
    KRYS_NODISCARD bool ConsumeFontVariantShorthand(TokenRange &tokens, PropertyParserState &state,
                                                    const PropertyShorthand &shorthand,
                                                    ShorthandResult &result) noexcept;

    /// @brief Parses the `font-synthesis` shorthand into its longhands.
    // https://drafts.csswg.org/css-fonts-4/#propdef-font-synthesis
    KRYS_NODISCARD bool ConsumeFontSynthesisShorthand(TokenRange &tokens, PropertyParserState &state,
                                                      const PropertyShorthand &shorthand,
                                                      ShorthandResult &result) noexcept;

    // <'override-colors'> = [ <integer [0,∞]> <color> ]#, the colours absolute
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-override-colors
    KRYS_NODISCARD Maybe<css::specified::OverrideColors>
      ConsumeOverrideColors(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'font-variant-ligatures'> = normal | none | [ <common-lig-values> || <discretionary-lig-values> ||
    //                             <historical-lig-values> || <contextual-alt-values> ]
    // https://drafts.csswg.org/css-fonts-4/#font-variant-ligatures-prop
    KRYS_NODISCARD Maybe<css::specified::FontVariantLigatures>
      ConsumeFontVariantLigatures(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'font-variant-numeric'> = normal | [ <numeric-figure-values> || <numeric-spacing-values> ||
    //                           <numeric-fraction-values> || ordinal || slashed-zero ]
    // https://drafts.csswg.org/css-fonts-4/#font-variant-numeric-prop
    KRYS_NODISCARD Maybe<css::specified::FontVariantNumeric>
      ConsumeFontVariantNumeric(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'font-variant-east-asian'> = normal | [ <east-asian-variant-values> || <east-asian-width-values> ||
    // ruby ]
    // https://drafts.csswg.org/css-fonts-4/#font-variant-east-asian-prop
    KRYS_NODISCARD Maybe<css::specified::FontVariantEastAsian>
      ConsumeFontVariantEastAsian(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}
