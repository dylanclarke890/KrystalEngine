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

#include "Krystal.Web/Css/Modules/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/Specified/CounterStyleDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

namespace krys::web::css::parse_property
{
  /// @brief The value of a counter-style descriptor's integer, calc() resolved without an element.
  template <auto R>
  KRYS_NODISCARD static int64 ParsedCounterStyleInteger(const css::specified::Integer<R> &integer) noexcept
  {
    return style::ConvertToStyle(integer, ToLengthConversionData::WithoutElement()).Value;
  }

  KRYS_NODISCARD static bool IsPredefinedCounterStyle(ValueId valueId) noexcept
  {
    // https://drafts.csswg.org/css-counter-styles-3/#predefined-counters

    return valueId >= ValueId::Disc && valueId <= ValueId::EthiopicNumeric;
  }

  Maybe<CustomIdentifier> ConsumeCounterStyle(TokenRange &tokens) noexcept
  {
    // <counter-style> = <counter-style-name excluding=none> | <symbols()>
    // https://drafts.csswg.org/css-counter-styles-3/#typedef-counter-style

    // FIXME: Implement support for `symbols()`.

    if (tokens.Peek().ValueId() == ValueId::None)
    {
      return null;
    }

    // A predefined style's name is lowercase.
    if (auto predefined = ConsumeIdentRaw(tokens, IsPredefinedCounterStyle))
    {
      return CustomIdentifier {CSSOMStringAtom {ToString(*predefined)}};
    }

    auto name = ConsumeCustomIdentRaw(tokens);
    return name ? Maybe<CustomIdentifier> {CustomIdentifier {CSSOMStringAtom {*name}}} : null;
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

  RefPtr<Value> ConsumeCounterStyleName(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <counter-style-name> is a <custom-ident> that is not an ASCII case-insensitive match for "none".
    // https://drafts.csswg.org/css-counter-styles-3/#typedef-counter-style-name

    auto valueId = tokens.Peek().ValueId();
    if (valueId == ValueId::None)
    {
      return nullptr;
    }

    // If the value is an ASCII case-insensitive match for any of the predefined counter styles, lowercase it.
    if (auto name = ConsumeCustomIdent(tokens, IsPredefinedCounterStyle(valueId)))
    {
      return name;
    }

    return nullptr;
  }

  RefPtr<Value> ConsumeCounterStyleSystem(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'system'> = cyclic | numeric | alphabetic | symbolic | additive | [fixed <integer>?] | [ extends
    // <counter-style-name> ] https://drafts.csswg.org/css-counter-styles-3/#counter-style-system

    using css::specified::CounterStyleSystemDescriptor;
    auto create = [](auto system) -> RefPtr<Value>
    {
      return TypedValue<CounterStyleSystemDescriptor>::Create(
        CounterStyleSystemDescriptor {krys::move(system)});
    };

    if (auto keyword = MetaConsumer<keywords::Cyclic, keywords::Numeric, keywords::Alphabetic,
                                    keywords::Symbolic, keywords::Additive>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword, create);
    }

    if (IsUASheetBehavior(state.Context.Mode))
    {
      if (auto keyword = MetaConsumer<
            keywords::InternalDisclosureClosed, keywords::InternalDisclosureOpen,
            keywords::InternalSimplifiedChineseInformal, keywords::InternalSimplifiedChineseFormal,
            keywords::InternalTraditionalChineseInformal, keywords::InternalTraditionalChineseFormal,
            keywords::InternalEthiopicNumeric>::Consume(tokens, state))
      {
        return krys::SwitchOn(*keyword, create);
      }
    }

    if (ConsumeIdentRaw<ValueId::Fixed>(tokens))
    {
      css::specified::FixedCounterStyleSystem fixed;
      if (tokens.IsAtEnd())
      {
        return create(fixed);
      }

      // If we have the `fixed` keyword but the range is not at the end, the next token must be a integer.
      // If it's not, this value is invalid.
      fixed.FirstSymbolValue = MetaConsumer<css::specified::Integer<>>::Consume(tokens, state);
      if (!fixed.FirstSymbolValue)
      {
        return nullptr;
      }
      return create(krys::move(fixed));
    }

    if (ConsumeIdentRaw<ValueId::Extends>(tokens))
    {
      // There must be a `<counter-style-name>` following the `extends` keyword. If there isn't, this value is
      // invalid.
      auto name = ConsumeCounterStyleName(tokens, state);
      if (!name)
      {
        return nullptr;
      }
      return create(css::specified::ExtendsCounterStyleSystem {
        .Name = CustomIdentifier {CSSOMStringAtom {Downcast<PrimitiveValue>(*name).StringValue()}}});
    }
    return nullptr;
  }

  RefPtr<Value> ConsumeCounterStyleRange(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'range'> = [ [ <integer> | infinite ]{2} ]# | auto
    // https://drafts.csswg.org/css-counter-styles-3/#counter-style-range
    using css::specified::CounterStyleRangeDescriptor;
    if (ConsumeIdentRaw<ValueId::Auto>(tokens))
    {
      return TypedValue<CounterStyleRangeDescriptor>::Create(CounterStyleRangeDescriptor {keywords::Auto {}});
    }

    using Bound = MetaConsumer<keywords::Infinite, css::specified::Integer<>>;
    CommaSeparatedList<css::specified::CounterStyleRange> ranges;
    do
    {
      auto lower = Bound::Consume(tokens, state);
      if (!lower)
      {
        return nullptr;
      }
      auto upper = Bound::Consume(tokens, state);
      if (!upper)
      {
        return nullptr;
      }

      // If the lower bound of any range is higher than the upper bound, the entire descriptor is invalid
      // and must be ignored.
      const auto *lowerInteger = std::get_if<css::specified::Integer<>>(&*lower);
      const auto *upperInteger = std::get_if<css::specified::Integer<>>(&*upper);
      if (lowerInteger && upperInteger
          && ParsedCounterStyleInteger(*lowerInteger) > ParsedCounterStyleInteger(*upperInteger))
      {
        return nullptr;
      }
      ranges.Value.push_back({.Lower = krys::move(*lower), .Upper = krys::move(*upper)});
    } while (ConsumeComma(tokens));

    if (!tokens.IsAtEnd())
    {
      return nullptr;
    }
    return TypedValue<CounterStyleRangeDescriptor>::Create(CounterStyleRangeDescriptor {krys::move(ranges)});
  }

  RefPtr<Value> ConsumeCounterStyleAdditiveSymbols(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'additive-symbols'> = [ <integer [0,∞]> && <symbol> ]#
    // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-additive-symbols
    using Weight = css::specified::Integer<NonNegative>;

    Maybe<int64> lastWeight;
    CommaSeparatedList<css::specified::AdditiveSymbol> symbols;
    do
    {
      auto weight = MetaConsumer<Weight>::Consume(tokens, state);
      auto symbol = PropertyParsing::ConsumeSymbol(tokens, state);
      if (!weight)
      {
        if (!symbol)
        {
          return nullptr;
        }
        weight = MetaConsumer<Weight>::Consume(tokens, state);
        if (!weight)
        {
          return nullptr;
        }
      }
      if (!symbol)
      {
        return nullptr;
      }

      // Additive tuples must be specified in order of strictly descending weight.
      auto weightValue = ParsedCounterStyleInteger(*weight);
      if (lastWeight && !(weightValue < lastWeight))
      {
        return nullptr;
      }
      lastWeight = weightValue;

      Ref<Value> symbolValue = krys::move(symbol);
      symbols.Value.push_back({.Weight = krys::move(*weight), .Symbol = krys::move(symbolValue)});
    } while (ConsumeComma(tokens));

    if (!tokens.IsAtEnd())
    {
      return nullptr;
    }
    return TypedValue<css::specified::AdditiveSymbols>::Create(
      css::specified::AdditiveSymbols {krys::move(symbols)});
  }
}
