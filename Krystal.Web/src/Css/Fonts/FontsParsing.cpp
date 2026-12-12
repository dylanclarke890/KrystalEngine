/*
 * Copyright (C) 2016 The Chromium Authors. All rights reserved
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

#include "Krystal.Web/Css/Fonts/FontsParsing.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFaceSources.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFamily.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariantAlternates.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariantEastAsian.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariantLigatures.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariantNumeric.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontWidth.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Syntax/Parsing/UnicodeRange.hpp"
#include "Krystal.Web/Css/Syntax/Token.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Syntax/TokenRangeGuard.hpp"
#include "Krystal.Web/Css/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/Css/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/FontTaggedSettings.hpp"

namespace krys::web::css::parse_property
{
  // MARK: - 'font-width'

  KRYS_NODISCARD static Maybe<UnresolvedFontWidth> ConsumeFontWidthUnresolved(TokenRange &tokens,
                                                                              PropertyParserState &) noexcept
  {
    // <'font-width'> = normal | <percentage [0,∞]> | ultra-condensed | extra-condensed | condensed |
    // semi-condensed | semi-expanded | expanded | extra-expanded | ultra-expanded
    // https://drafts.csswg.org/css-fonts-4/#propdef-font-width

    // FIXME: Add support for consuming the percentage value.
    // FIXME: Add a way to export this "raw" version from the generated PropertyParsing.

    auto keyword =
      ConsumeIdent<KeywordId::UltraCondensed, KeywordId::ExtraCondensed, KeywordId::Condensed,
                   KeywordId::SemiCondensed, KeywordId::Normal, KeywordId::SemiExpanded, KeywordId::Expanded,
                   KeywordId::ExtraExpanded, KeywordId::UltraExpanded>(tokens);
    if (!keyword)
    {
      return null;
    }
    return UnresolvedFontWidth {*keyword};
  }

  // MARK: - 'font-weight'

  KRYS_NODISCARD static Maybe<UnresolvedFontWeightNumber>
    ConsumeFontWeightNumberUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto tokensCopy = tokens;
    auto number = Parse<UnresolvedFontWeightNumber>(tokensCopy, state);
    if (!number)
    {
      return null;
    }

    tokens = tokensCopy;
    return number;
  }

  KRYS_NODISCARD static Maybe<UnresolvedFontWeight>
    ConsumeFontWeightUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'font-weight'> = normal | bold | bolder | lighter | <number [1,1000]>
    // https://drafts.csswg.org/css-fonts-4/#font-weight-prop

    if (auto keyword =
          ConsumeIdent<KeywordId::Normal, KeywordId::Bold, KeywordId::Bolder, KeywordId::Lighter>(tokens))
    {
      return UnresolvedFontWeight {*keyword};
    }
    if (auto fontWeightNumber = ConsumeFontWeightNumberUnresolved(tokens, state))
    {
      return UnresolvedFontWeight {krys::move(*fontWeightNumber)};
    }
    return null;
  }

  // MARK: - 'font-style'

  KRYS_NODISCARD static Maybe<UnresolvedFontStyleObliqueAngle>
    ConsumeFontStyleAngleUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto tokensCopy = tokens;

    auto angle = Parse<UnresolvedFontStyleObliqueAngle>(tokensCopy, state);
    if (!angle)
    {
      return null;
    }

    tokens = tokensCopy;
    return angle;
  }

  KRYS_NODISCARD static Maybe<UnresolvedFontStyle>
    ConsumeFontStyleUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto keyword = ConsumeIdent<KeywordId::Normal, KeywordId::Italic, KeywordId::Oblique>(tokens);
    if (!keyword)
    {
      return null;
    }

    if (*keyword == KeywordId::Oblique && !tokens.IsAtEnd())
    {
      if (auto angle = ConsumeFontStyleAngleUnresolved(tokens, state))
      {
        return UnresolvedFontStyle {krys::move(*angle)};
      }
    }

    return UnresolvedFontStyle {*keyword};
  }

  // MARK: - 'font-family'

  CSSOMStringAtom GenericFontFamily(KeywordId ident) noexcept
  {
    switch (ident)
    {
      case KeywordId::Serif:
      {
        return generic_font_family_names::SerifFamily();
      }
      case KeywordId::SansSerif:
      {
        return generic_font_family_names::SansSerifFamily();
      }
      case KeywordId::Cursive:
      {
        return generic_font_family_names::CursiveFamily();
      }
      case KeywordId::Fantasy:
      {
        return generic_font_family_names::FantasyFamily();
      }
      case KeywordId::Monospace:
      {
        return generic_font_family_names::MonospaceFamily();
      }
      case KeywordId::SystemUi:
      {
        return generic_font_family_names::SystemUiFamily();
      }
      case KeywordId::Math:
      {
        return generic_font_family_names::MathFamily();
      }
      default:
      {
        return null;
      }
    }
  }

  generic_font_family_names::FamilyNamesIndex GenericFontFamilyIndex(KeywordId ident) noexcept
  {
    switch (ident)
    {
      case KeywordId::Serif:
      {
        return generic_font_family_names::FamilyNamesIndex::SerifFamily;
      }
      case KeywordId::SansSerif:
      {
        return generic_font_family_names::FamilyNamesIndex::SansSerifFamily;
      }
      case KeywordId::Cursive:
      {
        return generic_font_family_names::FamilyNamesIndex::CursiveFamily;
      }
      case KeywordId::Fantasy:
      {
        return generic_font_family_names::FamilyNamesIndex::FantasyFamily;
      }
      case KeywordId::Monospace:
      {
        return generic_font_family_names::FamilyNamesIndex::MonospaceFamily;
      }
      case KeywordId::SystemUi:
      {
        return generic_font_family_names::FamilyNamesIndex::SystemUiFamily;
      }
      case KeywordId::Math:
      {
        return generic_font_family_names::FamilyNamesIndex::MathFamily;
      }
      default:
      {
        krys_debug_assert(false);
        return generic_font_family_names::FamilyNamesIndex::StandardFamily;
      }
    }
  }

  KRYS_NODISCARD static Maybe<KeywordId> ConsumeGenericFamilyUnresolved(TokenRange &tokens) noexcept
  {
    return ConsumeIdent<KeywordId::Serif, KeywordId::SansSerif, KeywordId::Cursive, KeywordId::Fantasy,
                        KeywordId::Monospace, KeywordId::SystemUi, KeywordId::Math>(tokens);
  }

  KRYS_NODISCARD static Maybe<UnresolvedFontFamily>
    ConsumeFontFamilyUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'font-family'> = [ <family-name> | <generic-family> ]#
    // https://drafts.csswg.org/css-fonts-4/#font-family-prop

    UnresolvedFontFamily list;
    do
    {
      if (auto ident = ConsumeGenericFamilyUnresolved(tokens))
      {
        list.emplace_back(*ident);
      }
      else
      {
        auto familyName = Parse<specified::FontFamilyName>(tokens, state);
        if (!familyName)
        {
          return null;
        }
        list.emplace_back(krys::move(familyName->Value));
      }
    } while (ConsumeComma(tokens));
    return list;
  }

  // MARK: - 'font-size'

  KRYS_NODISCARD static Maybe<UnresolvedFontSize>
    ConsumeFontSizeUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'font-size> = <absolute-size> | <relative-size> | <length-percentage [0,∞]> | math
    // https://drafts.csswg.org/css-fonts-4/#propdef-font-size

    // Additionally supports the user agent's `-internal-ruby-text`.

    // FIXME: Add a way to export this "raw" version from the generated PropertyParsing.

    if ((tokens.Peek().KeywordId() >= KeywordId::XxSmall && tokens.Peek().KeywordId() <= KeywordId::Larger)
        || tokens.Peek().KeywordId() == KeywordId::Math)
    {
      if (auto ident = ConsumeIdent(tokens))
      {
        return UnresolvedFontSize {*ident};
      }
      return null;
    }

    auto tokensCopy = tokens;

    auto lengthPercentage = Parse<specified::LengthPercentage<NonNegative>>(tokensCopy, state);
    if (!lengthPercentage)
    {
      return null;
    }

    tokens = tokensCopy;
    return UnresolvedFontSize {krys::move(*lengthPercentage)};
  }

  // MARK: - 'line-height'

  KRYS_NODISCARD static Maybe<UnresolvedFontLineHeight>
    ConsumeLineHeightUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'line-height'> = normal | <number [0,∞]> | <length-percentage [0,∞]>
    // https://www.w3.org/TR/css-inline-3/#line-height-property

    auto value =
      Parse<keywords::Normal, specified::Number<NonNegative>, specified::LengthPercentage<NonNegative>>(
        tokens, state);
    if (!value)
    {
      return null;
    }
    return krys::SwitchOn(
      *value, [](keywords::Normal) { return UnresolvedFontLineHeight {KeywordId::Normal}; },
      [](const auto &number) { return UnresolvedFontLineHeight {number}; });
  }

  // MARK: 'font' (shorthand)

  Maybe<UnresolvedFont> ParseUnresolvedFont(const CSSOMString &string, const Document &document,
                                            Maybe<ParserMode> parserModeOverride) noexcept
  {
    auto parserContext =
      ParserContext(parserModeOverride ? *parserModeOverride : StrictToParserMode(!document.InQuirksMode()));
    InputStream inputStream {string};
    Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto range = tokenizer.Tokens();

    range.DiscardWhitespace();

    auto state = PropertyParserState {.Context = parserContext};
    return ConsumeUnresolvedFont(range, state);
  }

  Maybe<UnresolvedFont> ConsumeUnresolvedFont(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    Maybe<UnresolvedFontStyle> fontStyle;
    Maybe<UnresolvedFontVariantCaps> fontVariantCaps;
    Maybe<UnresolvedFontWeight> fontWeight;
    Maybe<UnresolvedFontWidth> fontWidth;
    Maybe<UnresolvedFontSize> fontSize;
    Maybe<UnresolvedFontLineHeight> fontLineHeight;
    Maybe<UnresolvedFontFamily> fontFamily;

    // Optional font-style, font-variant, font-weight and font-width in any order.
    for (uint32 i = 0; i < 4 && !tokens.IsAtEnd(); ++i)
    {
      if (ConsumeIdent<KeywordId::Normal>(tokens))
      {
        continue;
      }
      if (!fontStyle && (fontStyle = ConsumeFontStyleUnresolved(tokens, state)))
      {
        continue;
      }
      if (!fontVariantCaps && (fontVariantCaps = ConsumeIdent<KeywordId::SmallCaps>(tokens)))
      {
        continue;
      }
      if (!fontWeight && (fontWeight = ConsumeFontWeightUnresolved(tokens, state)))
      {
        continue;
      }
      if (!fontWidth && (fontWidth = ConsumeFontWidthUnresolved(tokens, state)))
      {
        continue;
      }
      break;
    }

    if (tokens.IsAtEnd())
    {
      return null;
    }

    // Required 'font-size'.
    fontSize = ConsumeFontSizeUnresolved(tokens, state);
    if (!fontSize)
    {
      return null;
    }

    if (tokens.IsAtEnd())
    {
      return null;
    }

    if (ConsumeSlash(tokens))
    {
      // If a slash is consumed, a 'line-height' is required.
      fontLineHeight = ConsumeLineHeightUnresolved(tokens, state);
      if (!fontLineHeight)
      {
        return null;
      }
    }

    // Required 'font-family'.
    fontFamily = ConsumeFontFamilyUnresolved(tokens, state);
    if (!fontFamily)
    {
      return null;
    }

    if (!tokens.IsAtEnd())
    {
      return null;
    }

    return UnresolvedFont {
      .Style = fontStyle.value_or(UnresolvedFontStyle {KeywordId::Normal}),
      .VariantCaps = fontVariantCaps.value_or(KeywordId::Normal),
      .Weight = fontWeight.value_or(UnresolvedFontWeight {KeywordId::Normal}),
      .Width = fontWidth.value_or(UnresolvedFontWidth {KeywordId::Normal}),
      .Size = krys::move(*fontSize),
      .LineHeight = fontLineHeight.value_or(UnresolvedFontLineHeight {KeywordId::Normal}),
      .Family = krys::move(*fontFamily),
    };
  }

  // MARK: @font-face 'src'

  List<FontTechnology> ConsumeFontTech(TokenRange &tokens, PropertyParserState &, bool singleValue) noexcept
  {
    List<FontTechnology> technologies;
    auto args = ConsumeFunction(tokens);
    do
    {
      auto &arg = args.ConsumeIncludingWhitespace();
      if (arg.Type() != TokenType::Ident)
      {
        return {};
      }
      auto technology = FromKeywordId<FontTechnology>(arg.KeywordId());
      if (!technology)
      {
        return {};
      }
      technologies.push_back(*technology);
    } while (ConsumeComma(args) && !singleValue);
    if (!args.IsAtEnd())
    {
      return {};
    }
    return technologies;
  }

  KRYS_NODISCARD static bool IsFontFormatKeywordValid(KeywordId id) noexcept
  {
    switch (id)
    {
      case KeywordId::Collection:
      case KeywordId::EmbeddedOpentype:
      case KeywordId::Opentype:
      case KeywordId::Svg:
      case KeywordId::Truetype:
      case KeywordId::Woff:
      case KeywordId::Woff2:
      {
        return true;
      }
      default:
      {
        return false;
      }
    }
  }

  Maybe<CSSOMString> ConsumeFontFormat(TokenRange &tokens, PropertyParserState &,
                                       bool rejectStringValues) noexcept
  {
    // https://drafts.csswg.org/css-fonts/#descdef-font-face-src
    // FIXME: We allow any identifier here and convert to strings; specification calls for certain keywords
    // and legacy compatibility strings.
    auto args = ConsumeFunction(tokens);
    auto &arg = args.ConsumeIncludingWhitespace();
    if (!args.IsAtEnd())
    {
      return null;
    }
    if (arg.Type() == TokenType::Ident && IsFontFormatKeywordValid(arg.KeywordId()))
    {
      return CSSOMString {arg.IdentCodePoints()};
    }
    if (arg.Type() == TokenType::String && !rejectStringValues)
    {
      return CSSOMString {arg.IdentCodePoints()};
    }
    return null;
  }

  // MARK: @font-feature-values 'prelude family name list'

  List<CSSOMStringAtom> ConsumeFontFeatureValuesPreludeFamilyNameList(TokenRange &tokens,
                                                                      const ParserContext &context) noexcept
  {
    // <prelude-family-name-list> = <family-name>#
    // https://drafts.csswg.org/css-fonts/#font-feature-values-syntax

    auto state = PropertyParserState {.Context = context};
    List<CSSOMStringAtom> result;
    do
    {
      auto name = Parse<specified::FontFamilyName>(tokens, state);
      if (!name)
      {
        return {};
      }

      result.push_back(krys::move(name->Value));
    } while (ConsumeComma(tokens));
    return result;
  }

  /// @brief A `font-width` keyword: the `font` shorthand doesn't take percentages.
  KRYS_NODISCARD static Maybe<specified::FontWidth>
    ConsumeFontWidthKeyword(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (tokens.Peek().Type() != TokenType::Ident)
    {
      return null;
    }
    return Parse<specified::FontWidth>(tokens, state);
  }

  bool ConsumeFontShorthand(TokenRange &tokens, PropertyParserState &state,
                            const PropertyShorthand &shorthand, ShorthandResult &result) noexcept
  {
    if (IsSystemFontShorthand(tokens.Peek().KeywordId()))
    {
      auto systemFont = tokens.Consume().KeywordId();
      tokens.DiscardWhitespace();

      if (!tokens.IsAtEnd())
      {
        return false;
      }

      // We can't store properties (weight, size, etc.) of the system font here,
      // since those values can change (e.g. accessibility font sizes, or accessibility bold).
      // Parsing (correctly) doesn't re-run in response to updateStyleAfterChangeInEnvironment().
      // Instead, we store sentinel values, later replaced by environment-sensitive values
      // inside Style::BuilderCustom and Style::BuilderConverter.
      for (auto longhand : shorthand)
      {
        result.Add(longhand, Property::CreateSystemFont(longhand, systemFont), IsImplicit::Yes);
      }

      return true;
    }

    TokenRangeGuard guard {tokens};

    Array<Maybe<Property>, 7> values;
    auto &fontStyle = values[0];
    auto &fontVariantCaps = values[1];
    auto &fontWeight = values[2];
    auto &fontWidth = values[3];
    auto &fontSize = values[4];
    auto &lineHeight = values[5];
    auto &fontFamily = values[6];

    // Optional font-style, font-variant, font-width and font-weight, in any order.
    for (size_t i = 0uz; i < 4 && !tokens.IsAtEnd(); ++i)
    {
      if (ConsumeIdent<KeywordId::Normal>(tokens))
      {
        continue;
      }

      if (!fontStyle
          && (fontStyle = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::FontStyle, state)))
      {
        continue;
      }

      if (!fontVariantCaps
          && (fontVariantCaps = PropertyParsing::CreateKeywordProperty(
                PropertyId::FontVariantCaps, ConsumeIdent<KeywordId::SmallCaps>(tokens))))
      {
        continue;
      }

      if (!fontWeight
          && (fontWeight =
                PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::FontWeight, state)))
      {
        continue;
      }

      if (!fontWidth
          && (fontWidth = Property::Create(PropertyId::FontWidth, ConsumeFontWidthKeyword(tokens, state))))
      {
        continue;
      }

      break;
    }

    if (tokens.IsAtEnd())
    {
      return false;
    }

    fontSize = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::FontSize, state);
    if (!fontSize || tokens.IsAtEnd())
    {
      return false;
    }

    if (ConsumeSlash(tokens))
    {
      if (!ConsumeIdent<KeywordId::Normal>(tokens))
      {
        lineHeight = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::LineHeight, state);
        if (!lineHeight)
        {
          return false;
        }
      }

      if (tokens.IsAtEnd())
      {
        return false;
      }
    }

    fontFamily = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::FontFamily, state);
    if (!fontFamily)
    {
      return false;
    }

    guard.Commit();

    auto shorthandProperties = shorthand.Properties();
    for (auto &&[value, longhand] : std::views::zip(values, shorthandProperties.first(values.size())))
    {
      result.Add(longhand, krys::move(value), IsImplicit::Yes);
    }

    for (auto longhand : shorthandProperties.subspan(values.size()))
    {
      result.Add(longhand, null, IsImplicit::Yes);
    }

    return true;
  }

  bool ConsumeFontVariantShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                   ShorthandResult &result) noexcept
  {
    if (IdentMatches<KeywordId::Normal, KeywordId::None>(tokens.Peek().KeywordId()))
    {
      result.Add(PropertyId::FontVariantLigatures, Parse<specified::FontVariantLigatures>(tokens, state));
      result.Add(PropertyId::FontVariantCaps, null);
      result.Add(PropertyId::FontVariantAlternates, null);
      result.Add(PropertyId::FontVariantNumeric, null);
      result.Add(PropertyId::FontVariantEastAsian, null);
      result.Add(PropertyId::FontVariantPosition, null);
      result.Add(PropertyId::FontVariantEmoji, null);

      return true;
    }

    Maybe<Property> capsValue;
    Maybe<Property> alternatesValue;
    Maybe<Property> positionValue;
    Maybe<Property> eastAsianValue;
    Maybe<Property> emojiValue;

    Maybe<specified::CommonLigValues> commonLigatures;
    Maybe<specified::DiscretionaryLigValues> discretionaryLigatures;
    Maybe<specified::HistoricalLigValues> historicalLigatures;
    Maybe<specified::ContextualAltValues> contextualAlternates;
    Maybe<specified::NumericFigureValues> numericFigure;
    Maybe<specified::NumericSpacingValues> numericSpacing;
    Maybe<specified::NumericFractionValues> numericFraction;
    Maybe<keywords::Ordinal> ordinal;
    Maybe<keywords::SlashedZero> slashedZero;

    auto implicitLigatures = IsImplicit::Yes;
    auto implicitNumeric = IsImplicit::Yes;
    do
    {
      if (tokens.Peek().KeywordId() == KeywordId::Normal)
      {
        return false;
      }

      if (!capsValue
          && (capsValue =
                PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::FontVariantCaps, state)))
      {
        continue;
      }

      if (!positionValue
          && (positionValue =
                PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::FontVariantPosition, state)))
      {
        continue;
      }

      if (!alternatesValue
          && (alternatesValue = PropertyParsing::ParseStylePropertyLonghand(
                tokens, PropertyId::FontVariantAlternates, state)))
      {
        continue;
      }

      // A repeated ligature or numeric keyword matches nothing, so the value is invalid.
      if (ConsumeAnyOrderComponent(tokens, state, commonLigatures, discretionaryLigatures,
                                   historicalLigatures, contextualAlternates))
      {
        implicitLigatures = IsImplicit::No;
        continue;
      }
      if (ConsumeAnyOrderComponent(tokens, state, numericFigure, numericSpacing, numericFraction, ordinal,
                                   slashedZero))
      {
        implicitNumeric = IsImplicit::No;
        continue;
      }

      if (!eastAsianValue
          && (eastAsianValue =
                PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::FontVariantEastAsian, state)))
      {
        continue;
      }

      if (!emojiValue
          && (emojiValue =
                PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::FontVariantEmoji, state)))
      {
        continue;
      }

      // Saw some value that didn't match anything else.
      return false;
    } while (!tokens.IsAtEnd());

    using specified::FontVariantLigatures;
    using specified::FontVariantNumeric;
    result.Add(PropertyId::FontVariantLigatures,
               implicitLigatures == IsImplicit::Yes
                 ? FontVariantLigatures {keywords::Normal {}}
                 : FontVariantLigatures {specified::FontVariantLigaturesKeywords {
                     krys::move(commonLigatures), krys::move(discretionaryLigatures),
                     krys::move(historicalLigatures), krys::move(contextualAlternates)}},
               implicitLigatures);
    result.Add(PropertyId::FontVariantCaps, krys::move(capsValue));
    result.Add(PropertyId::FontVariantAlternates, krys::move(alternatesValue));
    result.Add(PropertyId::FontVariantNumeric,
               implicitNumeric == IsImplicit::Yes
                 ? FontVariantNumeric {keywords::Normal {}}
                 : FontVariantNumeric {specified::FontVariantNumericKeywords {
                     krys::move(numericFigure), krys::move(numericSpacing), krys::move(numericFraction),
                     ordinal, slashedZero}},
               implicitNumeric);
    result.Add(PropertyId::FontVariantEastAsian, krys::move(eastAsianValue));
    result.Add(PropertyId::FontVariantPosition, krys::move(positionValue));
    result.Add(PropertyId::FontVariantEmoji, krys::move(emojiValue));

    return true;
  }

  bool ConsumeFontSynthesisShorthand(TokenRange &tokens, PropertyParserState &, const PropertyShorthand &,
                                     ShorthandResult &result) noexcept
  {
    // none | [ weight || style || small-caps ]
    if (tokens.Peek().KeywordId() == KeywordId::None)
    {
      result.Add(
        PropertyId::FontSynthesisSmallCaps,
        PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisSmallCaps, ConsumeIdent(tokens)));
      result.Add(PropertyId::FontSynthesisStyle,
                 PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisStyle, KeywordId::None));
      result.Add(PropertyId::FontSynthesisWeight,
                 PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisWeight, KeywordId::None));
      return true;
    }

    bool foundWeight = false;
    bool foundStyle = false;
    bool foundSmallCaps = false;

    auto CheckAndMarkExistence = [](bool *found)
    {
      if (*found)
      {
        return false;
      }

      return *found = true;
    };

    while (!tokens.IsAtEnd())
    {
      auto ident = ConsumeIdent<KeywordId::Weight, KeywordId::Style, KeywordId::SmallCaps>(tokens);
      if (!ident)
      {
        return false;
      }

      switch (*ident)
      {
        case KeywordId::Weight:
        {
          if (!CheckAndMarkExistence(&foundWeight))
          {
            return false;
          }

          break;
        }
        case KeywordId::Style:
        {
          if (!CheckAndMarkExistence(&foundStyle))
          {
            return false;
          }

          break;
        }
        case KeywordId::SmallCaps:
        {
          if (!CheckAndMarkExistence(&foundSmallCaps))
          {
            return false;
          }

          break;
        }
        default:
        {
          krys_debug_assert(false);
          return false;
        }
      }
    }

    result.Add(PropertyId::FontSynthesisWeight,
               PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisWeight,
                                                      foundWeight ? KeywordId::Auto : KeywordId::None));
    result.Add(PropertyId::FontSynthesisStyle,
               PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisStyle,
                                                      foundStyle ? KeywordId::Auto : KeywordId::None));
    result.Add(PropertyId::FontSynthesisSmallCaps,
               PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisSmallCaps,
                                                      foundSmallCaps ? KeywordId::Auto : KeywordId::None));

    return true;
  }
}
