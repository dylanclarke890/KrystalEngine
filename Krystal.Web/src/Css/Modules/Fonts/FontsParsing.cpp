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

#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/Css/Modules/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFaceDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFaceSources.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFeatureSettings.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontPalette.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontSizeAdjust.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantAlternates.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantEastAsian.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantLigatures.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantNumeric.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariationSettings.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWidth.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/OverrideColors.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Parsing/UnicodeRange.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Token.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRangeGuard.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueIdMappings.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Specified.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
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

    auto keyword = ConsumeIdentRaw<ValueId::UltraCondensed, ValueId::ExtraCondensed, ValueId::Condensed,
                                   ValueId::SemiCondensed, ValueId::Normal, ValueId::SemiExpanded,
                                   ValueId::Expanded, ValueId::ExtraExpanded, ValueId::UltraExpanded>(tokens);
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
    auto number = MetaConsumer<UnresolvedFontWeightNumber>::Consume(tokensCopy, state);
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
          ConsumeIdentRaw<ValueId::Normal, ValueId::Bold, ValueId::Bolder, ValueId::Lighter>(tokens))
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

    auto angle = MetaConsumer<UnresolvedFontStyleObliqueAngle>::Consume(tokensCopy, state);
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
    auto keyword = ConsumeIdentRaw<ValueId::Normal, ValueId::Italic, ValueId::Oblique>(tokens);
    if (!keyword)
    {
      return null;
    }

    if (*keyword == ValueId::Oblique && !tokens.IsAtEnd())
    {
      if (auto angle = ConsumeFontStyleAngleUnresolved(tokens, state))
      {
        return UnresolvedFontStyle {krys::move(*angle)};
      }
    }

    return UnresolvedFontStyle {*keyword};
  }

  Maybe<css::specified::FontStyle> ConsumeFontStyle(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::FontStyle;
    auto keyword =
      MetaConsumer<keywords::Normal, keywords::Italic, keywords::Oblique>::Consume(tokens, state);
    if (!keyword)
    {
      return null;
    }

    if (krys::HoldsAlternative<keywords::Oblique>(*keyword) && !tokens.IsAtEnd())
    {
      if (auto angle = ConsumeFontStyleAngleUnresolved(tokens, state))
      {
        if (angle->IsKnownZero())
        {
          return FontStyle {keywords::Normal {}};
        }
        return FontStyle {css::specified::FontObliqueWithAngle {keywords::Oblique {}, krys::move(*angle)}};
      }
    }

    return krys::SwitchOn(*keyword, [](auto keyword) -> Maybe<FontStyle> { return FontStyle {keyword}; });
  }

  // MARK: - 'font-family'

  CSSOMStringAtom GenericFontFamily(ValueId ident) noexcept
  {
    switch (ident)
    {
      case ValueId::Serif:
      {
        return generic_font_family_names::SerifFamily();
      }
      case ValueId::SansSerif:
      {
        return generic_font_family_names::SansSerifFamily();
      }
      case ValueId::Cursive:
      {
        return generic_font_family_names::CursiveFamily();
      }
      case ValueId::Fantasy:
      {
        return generic_font_family_names::FantasyFamily();
      }
      case ValueId::Monospace:
      {
        return generic_font_family_names::MonospaceFamily();
      }
      case ValueId::SystemUi:
      {
        return generic_font_family_names::SystemUiFamily();
      }
      case ValueId::Math:
      {
        return generic_font_family_names::MathFamily();
      }
      default:
      {
        return null;
      }
    }
  }

  generic_font_family_names::FamilyNamesIndex GenericFontFamilyIndex(ValueId ident) noexcept
  {
    switch (ident)
    {
      case ValueId::Serif:
      {
        return generic_font_family_names::FamilyNamesIndex::SerifFamily;
      }
      case ValueId::SansSerif:
      {
        return generic_font_family_names::FamilyNamesIndex::SansSerifFamily;
      }
      case ValueId::Cursive:
      {
        return generic_font_family_names::FamilyNamesIndex::CursiveFamily;
      }
      case ValueId::Fantasy:
      {
        return generic_font_family_names::FamilyNamesIndex::FantasyFamily;
      }
      case ValueId::Monospace:
      {
        return generic_font_family_names::FamilyNamesIndex::MonospaceFamily;
      }
      case ValueId::SystemUi:
      {
        return generic_font_family_names::FamilyNamesIndex::SystemUiFamily;
      }
      case ValueId::Math:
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

  KRYS_NODISCARD static Maybe<CSSOMStringAtom> ConcatenateFamilyName(TokenRange &tokens) noexcept
  {
    StringBuilder builder;
    bool addedSpace = false;
    const Token &firstToken = tokens.Peek();
    while (tokens.Peek().Type() == TokenType::Ident)
    {
      if (!builder.IsEmpty())
      {
        builder.Append(u8' ');
        addedSpace = true;
      }
      builder.Append(tokens.ConsumeIncludingWhitespace().IdentCodePoints());
    }
    // <family-name> can't contain unquoted generic families
    if (!addedSpace
        && (!IsValidCustomIdentifier(firstToken.ValueId())
            || GenericFontFamily(firstToken.ValueId()) != null))
    {
      return null;
    }
    return CSSOMStringAtom {krys::move(builder)};
  }

  KRYS_NODISCARD static Maybe<CSSOMStringAtom> ConsumeFamilyNameUnresolved(TokenRange &tokens) noexcept
  {
    if (tokens.Peek().Type() == TokenType::String)
    {
      return CSSOMStringAtom {tokens.ConsumeIncludingWhitespace().IdentCodePoints()};
    }
    if (tokens.Peek().Type() != TokenType::Ident)
    {
      return null;
    }
    return ConcatenateFamilyName(tokens);
  }

  KRYS_NODISCARD static Maybe<ValueId> ConsumeGenericFamilyUnresolved(TokenRange &tokens) noexcept
  {
    return ConsumeIdentRaw<ValueId::Serif, ValueId::SansSerif, ValueId::Cursive, ValueId::Fantasy,
                           ValueId::Monospace, ValueId::SystemUi, ValueId::Math>(tokens);
  }

  KRYS_NODISCARD static Maybe<UnresolvedFontFamily> ConsumeFontFamilyUnresolved(TokenRange &tokens) noexcept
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
        auto familyName = ConsumeFamilyNameUnresolved(tokens);
        if (!familyName)
        {
          return null;
        }
        list.emplace_back(krys::move(*familyName));
      }
    } while (ConsumeComma(tokens));
    return list;
  }

  Maybe<css::specified::FontFamilies> ConsumeFontFamily(TokenRange &tokens,
                                                        PropertyParserState &state) noexcept
  {
    // <'font-family'> = [ <family-name> | <generic-family> ]#
    // https://drafts.csswg.org/css-fonts-4/#font-family-prop

    css::specified::FontFamilies families;
    do
    {
      if (auto generic =
            MetaConsumer<keywords::Serif, keywords::SansSerif, keywords::Cursive, keywords::Fantasy,
                         keywords::Monospace, keywords::SystemUi, keywords::Math>::Consume(tokens, state))
      {
        krys::SwitchOn(*generic,
                       [&](auto keyword) { families.Value.push_back(css::specified::FontFamily {keyword}); });
        continue;
      }
      auto name = ConsumeFamilyNameUnresolved(tokens);
      if (!name)
      {
        return null;
      }
      families.Value.push_back(css::specified::FontFamilyName {krys::move(*name)});
    } while (ConsumeComma(tokens));
    return krys::move(families);
  }

  // MARK: - 'font-size'

  KRYS_NODISCARD static Maybe<UnresolvedFontSize>
    ConsumeFontSizeUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'font-size> = <absolute-size> | <relative-size> | <length-percentage [0,∞]> | math
    // https://drafts.csswg.org/css-fonts-4/#propdef-font-size

    // Additionally supports the user agent's `-internal-ruby-text`.

    // FIXME: Add a way to export this "raw" version from the generated PropertyParsing.

    if ((tokens.Peek().ValueId() >= ValueId::XxSmall && tokens.Peek().ValueId() <= ValueId::Larger)
        || tokens.Peek().ValueId() == ValueId::Math)
    {
      if (auto ident = ConsumeIdentRaw(tokens))
      {
        return UnresolvedFontSize {*ident};
      }
      return null;
    }

    auto tokensCopy = tokens;

    auto lengthPercentage =
      MetaConsumer<css::specified::LengthPercentage<NonNegative>>::Consume(tokensCopy, state);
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

    using Consumer = MetaConsumer<keywords::Normal, css::specified::Number<NonNegative>,
                                  css::specified::LengthPercentage<NonNegative>>;

    return Consumer::Consume(
      tokens, state, [&](keywords::Normal) { return UnresolvedFontLineHeight {ValueId::Normal}; },
      [&](auto &&value) { return UnresolvedFontLineHeight {krys::move(value)}; });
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
      if (ConsumeIdentRaw<ValueId::Normal>(tokens))
      {
        continue;
      }
      if (!fontStyle && (fontStyle = ConsumeFontStyleUnresolved(tokens, state)))
      {
        continue;
      }
      if (!fontVariantCaps && (fontVariantCaps = ConsumeIdentRaw<ValueId::SmallCaps>(tokens)))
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
    fontFamily = ConsumeFontFamilyUnresolved(tokens);
    if (!fontFamily)
    {
      return null;
    }

    if (!tokens.IsAtEnd())
    {
      return null;
    }

    return UnresolvedFont {
      .Style = fontStyle.value_or(UnresolvedFontStyle {ValueId::Normal}),
      .VariantCaps = fontVariantCaps.value_or(ValueId::Normal),
      .Weight = fontWeight.value_or(UnresolvedFontWeight {ValueId::Normal}),
      .Width = fontWidth.value_or(UnresolvedFontWidth {ValueId::Normal}),
      .Size = krys::move(*fontSize),
      .LineHeight = fontLineHeight.value_or(UnresolvedFontLineHeight {ValueId::Normal}),
      .Family = krys::move(*fontFamily),
    };
  }

  // MARK: 'font-size-adjust'

  Maybe<css::specified::FontSizeAdjust> ConsumeFontSizeAdjust(TokenRange &tokens,
                                                              PropertyParserState &state) noexcept
  {
    using css::specified::FontSizeAdjust;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return FontSizeAdjust {keywords::None {}};
    }

    css::specified::FontSizeAdjustValue adjust {.Value = keywords::FromFont {}};
    if (auto metric = MetaConsumer<keywords::ExHeight, keywords::CapHeight, keywords::ChWidth,
                                   keywords::IcWidth, keywords::IcHeight>::Consume(tokens, state))
    {
      // ex-height is the default, so it's left out.
      if (!krys::HoldsAlternative<keywords::ExHeight>(*metric))
      {
        adjust.Metric = krys::move(*metric);
      }
    }
    auto value =
      MetaConsumer<keywords::FromFont, css::specified::Number<NonNegative, float>>::Consume(tokens, state);
    if (!value)
    {
      return null;
    }
    adjust.Value = krys::move(*value);
    return FontSizeAdjust {krys::move(adjust)};
  }

  // MARK: - @-rule descriptor consumers:

  // MARK: - @font-face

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
      auto technology = FromValueId<FontTechnology>(arg.ValueId());
      if (technology == FontTechnology::Invalid)
      {
        return {};
      }
      technologies.push_back(technology);
    } while (ConsumeComma(args) && !singleValue);
    if (!args.IsAtEnd())
    {
      return {};
    }
    return technologies;
  }

  KRYS_NODISCARD static bool IsFontFormatKeywordValid(ValueId id) noexcept
  {
    switch (id)
    {
      case ValueId::Collection:
      case ValueId::EmbeddedOpentype:
      case ValueId::Opentype:
      case ValueId::Svg:
      case ValueId::Truetype:
      case ValueId::Woff:
      case ValueId::Woff2:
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
    if (arg.Type() == TokenType::Ident && IsFontFormatKeywordValid(arg.ValueId()))
    {
      return CSSOMString {arg.IdentCodePoints()};
    }
    if (arg.Type() == TokenType::String && !rejectStringValues)
    {
      return CSSOMString {arg.IdentCodePoints()};
    }
    return null;
  }

  KRYS_NODISCARD static Maybe<css::specified::FontFaceSrcUrl>
    ConsumeFontFaceSrcUrl(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <font-src-uri>       = <url> [ format( <font-format> ) ]? [ tech( <font-tech># ) ]?

    // <font-format>        = <string> | collection | embedded-opentype | opentype | svg | truetype |
    //                        woff | woff2
    // <font-tech>          = <font-features-tech> | <color-font-tech> | variations | palettes | incremental
    // <font-features-tech> = features-opentype | features-aat | features-graphite
    // <color-font-tech>    = color-COLRv0 | color-COLRv1 | color-SVG | color-sbix | color-CBDT

    // https://drafts.csswg.org/css-fonts-4/#typedef-font-src

    auto location = ConsumeUrl(tokens, state, {});
    if (!location)
    {
      return null;
    }

    CSSOMString format;
    List<FontTechnology> technologies;
    if (tokens.Peek().FunctionId() == ValueId::Format)
    {
      auto consumedFormat = ConsumeFontFormat(tokens, state);
      if (!consumedFormat)
      {
        return null;
      }
      format = krys::move(*consumedFormat);
    }
    if (tokens.Peek().FunctionId() == ValueId::Tech)
    {
      technologies = ConsumeFontTech(tokens, state);
      if (technologies.empty())
      {
        return null;
      }
    }
    if (!tokens.IsAtEnd())
    {
      return null;
    }

    return css::specified::FontFaceSrcUrl {krys::move(*location), krys::move(format),
                                           krys::move(technologies)};
  }

  KRYS_NODISCARD static Maybe<css::specified::FontFaceSrcLocal>
    ConsumeFontFaceSrcLocal(TokenRange &tokens) noexcept
  {
    // <font-src-local>     = local( <family-name> )
    // https://drafts.csswg.org/css-fonts-4/#typedef-font-src

    TokenRange args = ConsumeFunction(tokens);
    auto familyName = ConsumeFamilyNameUnresolved(args);
    if (!familyName || !args.IsAtEnd() || !tokens.IsAtEnd())
    {
      return null;
    }
    return css::specified::FontFaceSrcLocal {krys::move(*familyName)};
  }

  Maybe<css::specified::FontFaceSources> ConsumeFontFaceSrc(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    // <font-src-list>      = <font-src>#

    // <font-src>           = <font-src-uri> | <font-src-local>
    // <font-src-uri>       = <url> [ format( <font-format> ) ]? [ tech( <font-tech># ) ]?
    // <font-src-local>     = local( <family-name> )

    // <font-format>        = <string> | collection | embedded-opentype | opentype | svg | truetype |
    //                        woff | woff2
    // <font-tech>          = <font-features-tech> | <color-font-tech> | variations | palettes | incremental
    // <font-features-tech> = features-opentype | features-aat | features-graphite
    // <color-font-tech>    = color-COLRv0 | color-COLRv1 | color-SVG | color-sbix | color-CBDT

    // https://drafts.csswg.org/css-fonts-4/#typedef-font-src

    css::specified::FontFaceSources sources;
    // Unsupported and invalid sources are dropped.
    auto consumeSource = [&](TokenRange &tokens)
    {
      const Token &token = tokens.Peek();
      if (token.Type() == TokenType::Url || token.FunctionId() == ValueId::Url)
      {
        if (auto url = ConsumeFontFaceSrcUrl(tokens, state))
        {
          sources.Value.push_back(krys::move(*url));
        }
      }
      else if (token.FunctionId() == ValueId::Local)
      {
        if (auto local = ConsumeFontFaceSrcLocal(tokens))
        {
          sources.Value.push_back(krys::move(*local));
        }
      }
    };
    while (!tokens.IsAtEnd())
    {
      auto begin = tokens;
      while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Comma)
      {
        tokens.DiscardComponentValue();
      }
      auto subrange = begin.RangeUntil(tokens);
      consumeSource(subrange);
      if (!tokens.IsAtEnd())
      {
        tokens.Discard();
        tokens.DiscardWhitespace();
      }
    }
    if (sources.Value.empty())
    {
      return null;
    }
    return krys::move(sources);
  }

  // MARK: @font-face 'font-family'

  Maybe<css::specified::FontFamilyName> ConsumeFontFaceFontFamily(TokenRange &tokens,
                                                                  PropertyParserState &) noexcept
  {
    // <'font-family'> = <family-name>
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-family
    auto familyName = ConsumeFamilyNameUnresolved(tokens);
    if (!familyName)
    {
      return null;
    }
    return css::specified::FontFamilyName {krys::move(*familyName)};
  }

  // MARK: @font-face 'font-style'

  Maybe<css::specified::FontFaceStyle> ConsumeFontFaceFontStyle(TokenRange &tokens,
                                                                PropertyParserState &state) noexcept
  {
    // <'font-style'> = auto | normal | italic | oblique [ <angle [-90deg,90deg]>{1,2} ]?
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-style
    using css::specified::FontFaceStyle;
    auto create = [](auto style) -> Maybe<FontFaceStyle>
    {
      return FontFaceStyle {krys::move(style)};
    };

    if (auto keyword = MetaConsumer<keywords::Normal, keywords::Italic>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword, create);
    }
    if (!ConsumeIdentRaw<ValueId::Oblique>(tokens))
    {
      return null;
    }
    if (tokens.IsAtEnd())
    {
      return create(keywords::Oblique {});
    }

    auto firstAngle = ConsumeFontStyleAngleUnresolved(tokens, state);
    if (!firstAngle)
    {
      return null;
    }
    if (tokens.IsAtEnd())
    {
      return create(css::specified::FontObliqueWithAngle {keywords::Oblique {}, krys::move(*firstAngle)});
    }

    auto secondAngle = ConsumeFontStyleAngleUnresolved(tokens, state);
    if (!secondAngle)
    {
      return null;
    }
    return create(
      SpaceSeparatedTuple {keywords::Oblique {}, krys::move(*firstAngle), krys::move(*secondAngle)});
  }

  // MARK: @font-face 'font-weight' and 'font-width'

  /// @brief One of the keywords @p Ks, or one or two @p TNumeric.
  template <typename T, typename TNumeric, typename... Ks>
  KRYS_NODISCARD static Maybe<T> ConsumeKeywordOrRange(TokenRange &tokens,
                                                       PropertyParserState &state) noexcept
  {
    auto create = [](auto value) -> Maybe<T>
    {
      return T {krys::move(value)};
    };

    if (auto keyword = MetaConsumer<Ks...>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword, create);
    }
    auto first = MetaConsumer<TNumeric>::Consume(tokens, state);
    if (!first)
    {
      return null;
    }
    if (auto second = MetaConsumer<TNumeric>::Consume(tokens, state))
    {
      return create(SpaceSeparatedPair<TNumeric> {krys::move(*first), krys::move(*second)});
    }
    return create(krys::move(*first));
  }

  Maybe<css::specified::FontFaceWeight> ConsumeFontFaceFontWeight(TokenRange &tokens,
                                                                  PropertyParserState &state) noexcept
  {
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-weight
    return ConsumeKeywordOrRange<css::specified::FontFaceWeight, css::specified::FontWeightNumber,
                                 keywords::Normal, keywords::Bold>(tokens, state);
  }

  Maybe<css::specified::FontFaceWidth> ConsumeFontFaceFontWidth(TokenRange &tokens,
                                                                PropertyParserState &state) noexcept
  {
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-width
    return ConsumeKeywordOrRange<css::specified::FontFaceWidth, css::specified::Percentage<NonNegative>,
                                 keywords::Normal, keywords::UltraCondensed, keywords::ExtraCondensed,
                                 keywords::Condensed, keywords::SemiCondensed, keywords::SemiExpanded,
                                 keywords::Expanded, keywords::ExtraExpanded, keywords::UltraExpanded>(tokens,
                                                                                                       state);
  }

  // MARK: @font-face 'unicode-range'

  Maybe<css::specified::UnicodeRanges> ConsumeFontFaceUnicodeRange(TokenRange &tokens,
                                                                   PropertyParserState &) noexcept
  {
    // <'unicode-range'> = <urange>#
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-unicode-range
    css::specified::UnicodeRanges ranges;
    do
    {
      auto range = ConsumeUnicodeRangeToken(tokens);
      if (!range)
      {
        return null;
      }
      ranges.Value.push_back(*range);
    } while (ConsumeComma(tokens));
    return krys::move(ranges);
  }

  // MARK: @font-palette-values 'font-family'

  Maybe<css::specified::FontPaletteFamilies>
    ConsumeFontPaletteValuesFontFamily(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <'font-family'> = <family-name>#
    // https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-font-family
    css::specified::FontPaletteFamilies families;
    do
    {
      auto familyName = ConsumeFamilyNameUnresolved(tokens);
      if (!familyName)
      {
        return null;
      }
      families.Value.push_back({krys::move(*familyName)});
    } while (ConsumeComma(tokens));
    return krys::move(families);
  }

  // MARK: @font-face 'font-feature-settings'

  KRYS_NODISCARD static Maybe<text::FontTag> ConsumeFontOpenTypeTag(TokenRange &tokens) noexcept
  {
    // <opentype-tag> = <string>
    // https://drafts.csswg.org/css-fonts/#typedef-opentype-tag

    text::FontTag tag;

    const auto &token = tokens.Peek();
    if (token.Type() != TokenType::String)
    {
      return null;
    }
    auto value = token.IdentCodePoints();
    if (value.size() != tag.size())
    {
      return null;
    }

    for (size_t i = 0; i < tag.size(); ++i)
    {
      // Limits the range of characters to 0x20-0x7E, following the tag name rules defined in the OpenType
      // specification.
      auto character = value[i];
      if (character < 0x20 || character > 0x7E)
      {
        return null;
      }

      tag[i] = static_cast<char>(character);
    }

    tokens.Discard();
    tokens.DiscardWhitespace();

    return tag;
  }

  KRYS_NODISCARD static Maybe<css::specified::FontFeatureTagValue>
    ConsumeFeatureTagValue(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <feature-tag-value> = <opentype-tag> [ <integer [0,∞]> | on | off ]?
    // https://drafts.csswg.org/css-fonts/#feature-tag-value

    auto tag = ConsumeFontOpenTypeTag(tokens);
    if (!tag)
    {
      return null;
    }

    css::specified::FontFeatureTagValue result {.Tag = {krys::move(*tag)}};
    if (tokens.IsAtEnd() || tokens.Peek().Type() == TokenType::Comma || ConsumeIdentRaw<ValueId::On>(tokens))
    {
      return result;
    }
    if (ConsumeIdentRaw<ValueId::Off>(tokens))
    {
      result.Value = css::specified::Integer<NonNegative> {css::specified::Integer<NonNegative>::Raw {0}};
      return result;
    }

    auto value = MetaConsumer<css::specified::Integer<NonNegative>>::Consume(tokens, state);
    if (!value)
    {
      return null;
    }
    // 1 is the default, so it's left out.
    if (auto raw = value->GetRaw(); !raw || raw->Value != 1)
    {
      result.Value = krys::move(*value);
    }
    return result;
  }

  Maybe<css::specified::FontFeatureSettings> ConsumeFontFeatureSettings(TokenRange &tokens,
                                                                        PropertyParserState &state) noexcept
  {
    using css::specified::FontFeatureSettings;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return FontFeatureSettings {keywords::Normal {}};
    }

    CommaSeparatedList<css::specified::FontFeatureTagValue> features;
    do
    {
      auto feature = ConsumeFeatureTagValue(tokens, state);
      if (!feature)
      {
        return null;
      }
      features.Value.push_back(krys::move(*feature));
    } while (ConsumeComma(tokens));
    return FontFeatureSettings {krys::move(features)};
  }

  // MARK: 'font-variation-settings'

  Maybe<css::specified::FontVariationSettings>
    ConsumeFontVariationSettings(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // normal | [ <opentype-tag> <number> ]#
    // https://drafts.csswg.org/css-fonts/#font-variation-settings-def

    using css::specified::FontVariationSettings;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return FontVariationSettings {keywords::Normal {}};
    }

    CommaSeparatedList<css::specified::FontVariationTagValue> variations;
    do
    {
      auto tag = ConsumeFontOpenTypeTag(tokens);
      if (!tag)
      {
        return null;
      }
      auto value = MetaConsumer<css::specified::Number<All, float>>::Consume(tokens, state);
      if (!value)
      {
        return null;
      }
      variations.Value.push_back({.Tag = {krys::move(*tag)}, .Value = krys::move(*value)});
    } while (ConsumeComma(tokens));
    return FontVariationSettings {krys::move(variations)};
  }

  // MARK: 'font-palette'

  Maybe<css::specified::FontPalette> ConsumeFontPalette(TokenRange &tokens,
                                                        PropertyParserState &state) noexcept
  {
    using css::specified::FontPalette;
    if (auto keyword =
          MetaConsumer<keywords::Normal, keywords::Light, keywords::Dark>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword,
                            [](auto keyword) -> Maybe<FontPalette> { return FontPalette {keyword}; });
    }
    // <palette-identifier> = <dashed-ident>
    if (auto name = ConsumeDashedIdentRaw(tokens))
    {
      return FontPalette {CustomIdentifier {CSSOMStringAtom {*name}}};
    }
    return null;
  }

  // MARK: 'font-variant-alternates'

  /// @brief Consumes a @p TFunction of one feature value's name, or of a list of them.
  template <typename TFunction>
  KRYS_NODISCARD static Maybe<TFunction> ConsumeFeatureValueNameFunction(TokenRange &tokens) noexcept
  {
    auto tokensAfterFunction = tokens;
    auto args = ConsumeFunction(tokensAfterFunction);
    auto consumeName = [&]() -> Maybe<CustomIdentifier>
    {
      auto name = ConsumeCustomIdentRaw(args);
      return name ? Maybe<CustomIdentifier> {CustomIdentifier {CSSOMStringAtom {*name}}} : null;
    };

    Maybe<TFunction> result;
    if constexpr (SameType<decltype(TFunction::Parameters), CustomIdentifier>)
    {
      if (auto name = consumeName())
      {
        result = TFunction {.Parameters = krys::move(*name)};
      }
    }
    else
    {
      CommaSeparatedList<CustomIdentifier> names;
      do
      {
        auto name = consumeName();
        if (!name)
        {
          return null;
        }
        names.Value.push_back(krys::move(*name));
      } while (ConsumeComma(args));
      result = TFunction {.Parameters = krys::move(names)};
    }
    if (!result || !args.IsAtEnd())
    {
      return null;
    }
    tokens = tokensAfterFunction;
    return result;
  }

  Maybe<css::specified::FontVariantAlternates> ConsumeFontVariantAlternates(TokenRange &tokens,
                                                                            PropertyParserState &) noexcept
  {
    using css::specified::FontVariantAlternates;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return FontVariantAlternates {keywords::Normal {}};
    }

    css::specified::FontVariantAlternatesFeatures features;
    auto consumeFeature = [&]<typename T>(Maybe<T> &feature)
    {
      if (feature)
      {
        return false;
      }
      if constexpr (SameType<T, keywords::HistoricalForms>)
      {
        if (ConsumeIdentRaw<ValueId::HistoricalForms>(tokens))
        {
          feature.emplace();
        }
      }
      else if (tokens.Peek().FunctionId() == T::Name)
      {
        feature = ConsumeFeatureValueNameFunction<T>(tokens);
      }
      return feature.has_value();
    };
    bool consumedAny = false;
    while (consumeFeature(features.Stylistic) || consumeFeature(features.HistoricalForms)
           || consumeFeature(features.Styleset) || consumeFeature(features.CharacterVariant)
           || consumeFeature(features.Swash) || consumeFeature(features.Ornaments)
           || consumeFeature(features.Annotation))
    {
      consumedAny = true;
    }
    if (!consumedAny)
    {
      return null;
    }
    return FontVariantAlternates {krys::move(features)};
  }

  // MARK: - @font-feature-values

  // MARK: @font-feature-values 'prelude family name list'

  List<CSSOMStringAtom> ConsumeFontFeatureValuesPreludeFamilyNameList(TokenRange &tokens,
                                                                      const ParserContext &) noexcept
  {
    // <prelude-family-name-list> = <family-name>#
    // https://drafts.csswg.org/css-fonts/#font-feature-values-syntax

    List<CSSOMStringAtom> result;
    do
    {
      auto name = ConsumeFamilyNameUnresolved(tokens);
      if (!name)
      {
        return {};
      }

      result.push_back(krys::move(*name));
    } while (ConsumeComma(tokens));
    return result;
  }

  /// @brief A `font-width` keyword: the `font` shorthand doesn't take percentages.
  KRYS_NODISCARD static Maybe<css::specified::FontWidth>
    ConsumeFontWidthKeyword(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (tokens.Peek().Type() != TokenType::Ident)
    {
      return null;
    }
    return ConsumeSpecified<css::specified::FontWidth>(tokens, state);
  }

  bool ConsumeFontShorthand(TokenRange &tokens, PropertyParserState &state,
                            const PropertyShorthand &shorthand, PropertyParserResult &result) noexcept
  {
    if (IsSystemFontShorthand(tokens.Peek().ValueId()))
    {
      auto systemFont = tokens.Consume().ValueId();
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
        result.AddPropertyForCurrentShorthand(
          state, longhand, Property::CreateSystemFont(longhand, systemFont), IsImplicit::Yes);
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
      if (ConsumeIdentRaw<ValueId::Normal>(tokens))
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
                PropertyId::FontVariantCaps, ConsumeIdentRaw<ValueId::SmallCaps>(tokens))))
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
      if (!ConsumeIdentRaw<ValueId::Normal>(tokens))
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
    if (!fontFamily || !tokens.IsAtEnd())
    {
      return false;
    }

    guard.Commit();

    auto shorthandProperties = shorthand.Properties();
    for (auto &&[value, longhand] : std::views::zip(values, shorthandProperties.first(values.size())))
    {
      result.AddPropertyForCurrentShorthand(state, longhand, krys::move(value), IsImplicit::Yes);
    }

    for (auto longhand : shorthandProperties.subspan(values.size()))
    {
      result.AddPropertyForCurrentShorthand(state, longhand, null, IsImplicit::Yes);
    }

    return true;
  }

  bool ConsumeFontVariantShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                   PropertyParserResult &result) noexcept
  {
    if (IdentMatches<ValueId::Normal, ValueId::None>(tokens.Peek().ValueId()))
    {
      result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantLigatures,
                                            ConsumeFontVariantLigatures(tokens, state));
      result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantCaps, null);
      result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantAlternates, null);
      result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantNumeric, null);
      result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantEastAsian, null);
      result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantPosition, null);
      result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantEmoji, null);

      return tokens.IsAtEnd();
    }

    Maybe<Property> capsValue;
    Maybe<Property> alternatesValue;
    Maybe<Property> positionValue;
    Maybe<Property> eastAsianValue;
    Maybe<Property> emojiValue;

    css::specified::FontVariantLigaturesKeywords ligatures;
    css::specified::FontVariantNumericKeywords numeric;

    auto implicitLigatures = IsImplicit::Yes;
    auto implicitNumeric = IsImplicit::Yes;
    do
    {
      if (tokens.Peek().ValueId() == ValueId::Normal)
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
      if (ConsumeAnyOrderComponent(tokens, state, ligatures.Common, ligatures.Discretionary,
                                   ligatures.Historical, ligatures.Contextual))
      {
        implicitLigatures = IsImplicit::No;
        continue;
      }
      if (ConsumeAnyOrderComponent(tokens, state, numeric.Figure, numeric.Spacing, numeric.Fraction,
                                   numeric.Ordinal, numeric.SlashedZero))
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

    using css::specified::FontVariantLigatures;
    using css::specified::FontVariantNumeric;
    result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantLigatures,
                                          implicitLigatures == IsImplicit::Yes
                                            ? FontVariantLigatures {keywords::Normal {}}
                                            : FontVariantLigatures {krys::move(ligatures)},
                                          implicitLigatures);
    result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantCaps, krys::move(capsValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantAlternates,
                                          krys::move(alternatesValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantNumeric,
                                          implicitNumeric == IsImplicit::Yes
                                            ? FontVariantNumeric {keywords::Normal {}}
                                            : FontVariantNumeric {krys::move(numeric)},
                                          implicitNumeric);
    result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantEastAsian,
                                          krys::move(eastAsianValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantPosition, krys::move(positionValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::FontVariantEmoji, krys::move(emojiValue));

    return true;
  }

  bool ConsumeFontSynthesisShorthand(TokenRange &tokens, PropertyParserState &state,
                                     const PropertyShorthand &, PropertyParserResult &result) noexcept
  {
    // none | [ weight || style || small-caps ]
    if (tokens.Peek().ValueId() == ValueId::None)
    {
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::FontSynthesisSmallCaps,
        PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisSmallCaps, ConsumeIdentRaw(tokens)));
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::FontSynthesisStyle,
        PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisStyle, ValueId::None));
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::FontSynthesisWeight,
        PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisWeight, ValueId::None));
      return tokens.IsAtEnd();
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
      auto ident = ConsumeIdentRaw<ValueId::Weight, ValueId::Style, ValueId::SmallCaps>(tokens);
      if (!ident)
      {
        return false;
      }

      switch (*ident)
      {
        case ValueId::Weight:
        {
          if (!CheckAndMarkExistence(&foundWeight))
          {
            return false;
          }

          break;
        }
        case ValueId::Style:
        {
          if (!CheckAndMarkExistence(&foundStyle))
          {
            return false;
          }

          break;
        }
        case ValueId::SmallCaps:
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

    result.AddPropertyForCurrentShorthand(
      state, PropertyId::FontSynthesisWeight,
      PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisWeight,
                                             foundWeight ? ValueId::Auto : ValueId::None));
    result.AddPropertyForCurrentShorthand(
      state, PropertyId::FontSynthesisStyle,
      PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisStyle,
                                             foundStyle ? ValueId::Auto : ValueId::None));
    result.AddPropertyForCurrentShorthand(
      state, PropertyId::FontSynthesisSmallCaps,
      PropertyParsing::CreateKeywordProperty(PropertyId::FontSynthesisSmallCaps,
                                             foundSmallCaps ? ValueId::Auto : ValueId::None));

    return true;
  }

  Maybe<css::specified::OverrideColors> ConsumeOverrideColors(TokenRange &tokens,
                                                              PropertyParserState &state) noexcept
  {
    CommaSeparatedList<css::specified::OverrideColor> colors;
    do
    {
      auto index = MetaConsumer<css::specified::Integer<NonNegative>>::Consume(tokens, state);
      if (!index)
      {
        return null;
      }
      auto color = ConsumeUnresolvedColor(tokens, state, {.AllowedColorTypes = {ColorType::Absolute}});
      if (!color)
      {
        return null;
      }
      colors.Value.push_back({.Index = krys::move(*index), .Color = krys::move(*color)});
    } while (ConsumeComma(tokens));
    return css::specified::OverrideColors {krys::move(colors)};
  }

  Maybe<css::specified::FontVariantLigatures> ConsumeFontVariantLigatures(TokenRange &tokens,
                                                                          PropertyParserState &state) noexcept
  {
    using css::specified::FontVariantLigatures;
    if (auto keyword = MetaConsumer<keywords::Normal, keywords::None>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword, [](auto keyword) -> Maybe<FontVariantLigatures>
                            { return FontVariantLigatures {keyword}; });
    }

    css::specified::FontVariantLigaturesKeywords ligatures;
    if (!ConsumeAnyOrder(tokens, state, ligatures.Common, ligatures.Discretionary, ligatures.Historical,
                         ligatures.Contextual))
    {
      return null;
    }
    return FontVariantLigatures {krys::move(ligatures)};
  }

  Maybe<css::specified::FontVariantNumeric> ConsumeFontVariantNumeric(TokenRange &tokens,
                                                                      PropertyParserState &state) noexcept
  {
    using css::specified::FontVariantNumeric;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return FontVariantNumeric {keywords::Normal {}};
    }

    css::specified::FontVariantNumericKeywords numeric;
    if (!ConsumeAnyOrder(tokens, state, numeric.Figure, numeric.Spacing, numeric.Fraction, numeric.Ordinal,
                         numeric.SlashedZero))
    {
      return null;
    }
    return FontVariantNumeric {krys::move(numeric)};
  }

  Maybe<css::specified::FontVariantEastAsian> ConsumeFontVariantEastAsian(TokenRange &tokens,
                                                                          PropertyParserState &state) noexcept
  {
    using css::specified::FontVariantEastAsian;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return FontVariantEastAsian {keywords::Normal {}};
    }

    css::specified::FontVariantEastAsianKeywords eastAsian;
    if (!ConsumeAnyOrder(tokens, state, eastAsian.EastAsianVariant, eastAsian.Width, eastAsian.Ruby))
    {
      return null;
    }
    return FontVariantEastAsian {krys::move(eastAsian)};
  }
}
