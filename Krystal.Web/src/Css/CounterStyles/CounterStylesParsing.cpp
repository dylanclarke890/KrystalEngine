/*
 * Copyright (C) 2016-2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/AdditiveSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleFallback.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleNegative.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStylePad.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleRangeDescriptor.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSpeakAs.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSystemDescriptor.hpp"
#include "Krystal.Web/Css/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::parse_property
{
  /// @brief The value of a counter-style descriptor's integer, calc() resolved without an element.
  template <auto R>
  KRYS_NODISCARD static int64 ParsedCounterStyleInteger(const css::specified::Integer<R> &integer) noexcept
  {
    return ToComputed(integer, ToLengthConversionData::WithoutElement()).Value;
  }

  KRYS_NODISCARD static bool IsPredefinedCounterStyle(ValueId valueId) noexcept
  {
    // https://drafts.csswg.org/css-counter-styles-3/#predefined-counters

    return valueId >= ValueId::Disc && valueId <= ValueId::EthiopicNumeric;
  }

  KRYS_NODISCARD static Maybe<CustomIdentifier> ConsumeCounterStyleName(TokenRange &tokens) noexcept
  {
    // <counter-style-name> is a <custom-ident> that is not an ASCII case-insensitive match for "none".
    // https://drafts.csswg.org/css-counter-styles-3/#typedef-counter-style-name

    auto valueId = tokens.Peek().ValueId();
    if (valueId == ValueId::None)
    {
      return null;
    }

    auto name = ConsumeCustomIdent(tokens);
    if (!name)
    {
      return null;
    }
    // A predefined style's name is lowercase.
    if (IsPredefinedCounterStyle(valueId))
    {
      name = krys::text::ToASCIILower(*name);
    }
    return CustomIdentifier {CSSOMStringAtom {*name}};
  }

  Maybe<CustomIdentifier> ConsumeCounterStyle(TokenRange &tokens) noexcept
  {
    // <counter-style> = <counter-style-name> | <symbols()>
    // https://drafts.csswg.org/css-counter-styles-3/#typedef-counter-style

    // FIXME: Implement support for `symbols()`.
    return ConsumeCounterStyleName(tokens);
  }

  CSSOMStringAtom ConsumeCounterStyleNameInPrelude(TokenRange &prelude, ParserMode mode) noexcept
  {
    // In the context of the prelude of an @counter-style rule, a <counter-style-name> must not be an
    // ASCII case-insensitive match for "decimal", "disc", "square", "circle", "disclosure-open" and
    // "disclosure-closed". No <counter-style-name>, prelude or not, may be an ASCII case-insensitive
    // match for "none".
    // https://drafts.csswg.org/css-counter-styles-3/#typedef-counter-style-name

    auto &nameToken = prelude.ConsumeIncludingWhitespace();
    if (!prelude.IsAtEnd())
    {
      return null;
    }

    // Ensure this token is a valid <custom-ident>.
    if (nameToken.Type() != TokenType::Ident || !IsValidCustomIdentifier(nameToken.ValueId()))
    {
      return null;
    }

    auto id = nameToken.ValueId();
    if (IdentMatches<ValueId::None>(id)
        || (!IsUASheetBehavior(mode)
            && IdentMatches<ValueId::Decimal, ValueId::Disc, ValueId::Circle, ValueId::Square,
                            ValueId::DisclosureOpen, ValueId::DisclosureClosed>(id)))
    {
      return null;
    }

    auto name = nameToken.IdentCodePoints();
    return IsPredefinedCounterStyle(nameToken.ValueId()) ? CSSOMStringAtom(krys::text::ToASCIILower(name))
                                                         : CSSOMStringAtom(name);
  }

  Maybe<css::specified::CounterStyleSymbol> ConsumeCounterStyleSymbol(TokenRange &tokens,
                                                                      PropertyParserState &state) noexcept
  {
    // <symbol> = <string> | <image> | <custom-ident>
    // https://drafts.csswg.org/css-counter-styles-3/#typedef-symbol
    using css::specified::CounterStyleSymbol;

    if (auto string = ConsumeString(tokens))
    {
      return CounterStyleSymbol {CSSOMStringAtom {*string}};
    }
    if (auto image =
          ConsumeImage(tokens, state, {AllowedImageType::UrlFunction, AllowedImageType::GeneratedImage}))
    {
      return CounterStyleSymbol {krys::move(*image)};
    }
    if (auto identifier = ConsumeCustomIdent(tokens))
    {
      return CounterStyleSymbol {CustomIdentifier {CSSOMStringAtom {*identifier}}};
    }
    return null;
  }

  /// @brief `<integer [0,∞]> && <symbol>`.
  KRYS_NODISCARD static Maybe<Pair<css::specified::Integer<NonNegative>, css::specified::CounterStyleSymbol>>
    ConsumeIntegerAndSymbol(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using Integer = css::specified::Integer<NonNegative>;

    auto integer = Parse<Integer>(tokens, state);
    auto symbol = ConsumeCounterStyleSymbol(tokens, state);
    if (!integer && symbol)
    {
      integer = Parse<Integer>(tokens, state);
    }
    if (!integer || !symbol)
    {
      return null;
    }
    return Pair<Integer, css::specified::CounterStyleSymbol> {krys::move(*integer), krys::move(*symbol)};
  }

  Maybe<css::specified::CounterStyleSymbols> ConsumeCounterStyleSymbols(TokenRange &tokens,
                                                                        PropertyParserState &state) noexcept
  {
    css::specified::CounterStyleSymbols symbols;
    while (auto symbol = ConsumeCounterStyleSymbol(tokens, state))
    {
      symbols->push_back(krys::move(*symbol));
    }
    if (symbols.empty())
    {
      return null;
    }
    return krys::move(symbols);
  }

  Maybe<css::specified::CounterStyleNegative> ConsumeCounterStyleNegative(TokenRange &tokens,
                                                                          PropertyParserState &state) noexcept
  {
    auto prefix = ConsumeCounterStyleSymbol(tokens, state);
    if (!prefix)
    {
      return null;
    }
    auto suffix = ConsumeCounterStyleSymbol(tokens, state);
    return css::specified::CounterStyleNegative {.Prefix = krys::move(*prefix), .Suffix = krys::move(suffix)};
  }

  Maybe<css::specified::CounterStylePad> ConsumeCounterStylePad(TokenRange &tokens,
                                                                PropertyParserState &state) noexcept
  {
    auto pad = ConsumeIntegerAndSymbol(tokens, state);
    if (!pad)
    {
      return null;
    }
    return css::specified::CounterStylePad {.MinimumLength = krys::move(pad->first),
                                            .Symbol = krys::move(pad->second)};
  }

  Maybe<css::specified::CounterStyleFallback> ConsumeCounterStyleFallback(TokenRange &tokens,
                                                                          PropertyParserState &) noexcept
  {
    auto name = ConsumeCounterStyleName(tokens);
    if (!name)
    {
      return null;
    }
    return krys::move(*name);
  }

  Maybe<css::specified::CounterStyleSpeakAs> ConsumeCounterStyleSpeakAs(TokenRange &tokens,
                                                                        PropertyParserState &state) noexcept
  {
    using css::specified::CounterStyleSpeakAs;
    auto create = [](auto value) -> Maybe<CounterStyleSpeakAs>
    {
      return CounterStyleSpeakAs {krys::move(value)};
    };

    if (auto keyword =
          Parse<keywords::Auto, keywords::Bullets, keywords::Numbers, keywords::Words, keywords::SpellOut>(
            tokens, state))
    {
      return krys::SwitchOn(*keyword, create);
    }
    auto name = ConsumeCounterStyleName(tokens);
    return name ? create(krys::move(*name)) : null;
  }

  Maybe<css::specified::CounterStyleSystemDescriptor>
    ConsumeCounterStyleSystem(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'system'> = cyclic | numeric | alphabetic | symbolic | additive | [fixed <integer>?] | [ extends
    // <counter-style-name> ] https://drafts.csswg.org/css-counter-styles-3/#counter-style-system

    using css::specified::CounterStyleSystemDescriptor;
    auto create = [](auto system) -> Maybe<CounterStyleSystemDescriptor>
    {
      return CounterStyleSystemDescriptor {krys::move(system)};
    };

    if (auto keyword = Parse<keywords::Cyclic, keywords::Numeric, keywords::Alphabetic, keywords::Symbolic,
                             keywords::Additive>(tokens, state))
    {
      return krys::SwitchOn(*keyword, create);
    }

    if (IsUASheetBehavior(state.Context.Mode))
    {
      if (auto keyword =
            Parse<keywords::InternalDisclosureClosed, keywords::InternalDisclosureOpen,
                  keywords::InternalSimplifiedChineseInformal, keywords::InternalSimplifiedChineseFormal,
                  keywords::InternalTraditionalChineseInformal, keywords::InternalTraditionalChineseFormal,
                  keywords::InternalEthiopicNumeric>(tokens, state))
      {
        return krys::SwitchOn(*keyword, create);
      }
    }

    if (ConsumeIdent<ValueId::Fixed>(tokens))
    {
      css::specified::FixedCounterStyleSystem fixed;
      if (tokens.IsAtEnd())
      {
        return create(fixed);
      }

      // If we have the `fixed` keyword but the range is not at the end, the next token must be a integer.
      // If it's not, this value is invalid.
      fixed.FirstSymbolValue = Parse<css::specified::Integer<>>(tokens, state);
      if (!fixed.FirstSymbolValue)
      {
        return null;
      }
      return create(krys::move(fixed));
    }

    if (ConsumeIdent<ValueId::Extends>(tokens))
    {
      // There must be a `<counter-style-name>` following the `extends` keyword. If there isn't, this value is
      // invalid.
      auto name = ConsumeCounterStyleName(tokens);
      if (!name)
      {
        return null;
      }
      return create(css::specified::ExtendsCounterStyleSystem {.Name = krys::move(*name)});
    }
    return null;
  }

  Maybe<css::specified::CounterStyleRangeDescriptor>
    ConsumeCounterStyleRange(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'range'> = [ [ <integer> | infinite ]{2} ]# | auto
    // https://drafts.csswg.org/css-counter-styles-3/#counter-style-range
    using css::specified::CounterStyleRangeDescriptor;
    if (ConsumeIdent<ValueId::Auto>(tokens))
    {
      return CounterStyleRangeDescriptor {keywords::Auto {}};
    }

    CommaSeparated<SmallList<css::specified::CounterStyleRange, 0>> ranges;
    do
    {
      auto lower = Parse<keywords::Infinite, css::specified::Integer<>>(tokens, state);
      if (!lower)
      {
        return null;
      }
      auto upper = Parse<keywords::Infinite, css::specified::Integer<>>(tokens, state);
      if (!upper)
      {
        return null;
      }

      // If the lower bound of any range is higher than the upper bound, the entire descriptor is invalid
      // and must be ignored.
      const auto *lowerInteger = std::get_if<css::specified::Integer<>>(&*lower);
      const auto *upperInteger = std::get_if<css::specified::Integer<>>(&*upper);
      if (lowerInteger && upperInteger
          && ParsedCounterStyleInteger(*lowerInteger) > ParsedCounterStyleInteger(*upperInteger))
      {
        return null;
      }
      ranges->push_back({.Lower = krys::move(*lower), .Upper = krys::move(*upper)});
    } while (ConsumeComma(tokens));

    if (!tokens.IsAtEnd())
    {
      return null;
    }
    return CounterStyleRangeDescriptor {krys::move(ranges)};
  }

  Maybe<css::specified::AdditiveSymbols>
    ConsumeCounterStyleAdditiveSymbols(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'additive-symbols'> = [ <integer [0,∞]> && <symbol> ]#
    // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-additive-symbols
    Maybe<int64> lastWeight;
    CommaSeparated<SmallList<css::specified::AdditiveSymbol, 0>> symbols;
    do
    {
      auto additiveSymbol = ConsumeIntegerAndSymbol(tokens, state);
      if (!additiveSymbol)
      {
        return null;
      }

      // Additive tuples must be specified in order of strictly descending weight.
      auto weightValue = ParsedCounterStyleInteger(additiveSymbol->first);
      if (lastWeight && !(weightValue < lastWeight))
      {
        return null;
      }
      lastWeight = weightValue;

      symbols->push_back(
        {.Weight = krys::move(additiveSymbol->first), .Symbol = krys::move(additiveSymbol->second)});
    } while (ConsumeComma(tokens));

    if (!tokens.IsAtEnd())
    {
      return null;
    }
    return css::specified::AdditiveSymbols {krys::move(symbols)};
  }
}
