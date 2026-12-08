/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Syntax/Token.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/Range.hpp"
#include "Krystal.Web/Css/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/AllowedSymbols.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include <algorithm>
#include <cmath>
#include <tuple>

namespace krys::web::css
{
  // FIXME: Bailing on infinity during validation does not seem to match the intent of the spec,
  // though due to the use of "implementation-defined" it may still be conforming. The spec states:
  //
  //   "When a value cannot be explicitly supported due to range/precision limitations, it must
  //    be converted to the closest value supported by the implementation, but how the implementation
  //    defines "closest" is implementation-defined as well."
  //
  // Angles have the additional restriction that:
  //
  //   "If an <angle> must be converted due to exceeding the implementation-defined range of supported
  //    values, it must be clamped to the nearest supported multiple of 360deg."
  //
  // (https://drafts.csswg.org/css-values-4/#numeric-types)
  //
  // The infinity here is produced by the parser when a parsed number is no representable in
  // as a double. A potentially more appropriate behavior would be to have the parser use
  // std::numeric_limits<double>::max() instead. For angles, this would require further integration
  // with the fast_float library (or whatever is currently being used to parse the number) to
  // extract the correct modulo 360deg value.

  /// @brief Whether @p literal is finite and in its range.
  template <IsNumericLiteral T>
  KRYS_NODISCARD bool IsInRange(const T &literal) noexcept
  {
    if (std::isinf(literal.Value))
    {
      return false;
    }

    if constexpr ((T::Range.Min == 0 || T::Range.Min == -Range::Inf)
                  && (T::Range.Max == 0 || T::Range.Max == Range::Inf))
    {
      // These are the same in any unit.
      return literal.Value >= T::Range.Min && literal.Value <= T::Range.Max;
    }
    else
    {
      static_assert(
        SingleValueUnitEnum<typename T::UnitType> || requires { Canonicalize(literal); },
        "lengths only support ranges that end at 0 or infinity");
      auto value = literal.Value;
      if constexpr (!SingleValueUnitEnum<typename T::UnitType>)
      {
        value = Canonicalize(literal);
      }
      return value >= T::Range.Min && value <= T::Range.Max;
    }
  }

  namespace detail_number_definitions
  {
    template <typename T>
    constexpr bool IsLength = T::Kind == NumericKind::Length || T::Kind == NumericKind::LengthPercentage;

    /// @brief The units of @p T's dimensions, without its percentages.
    template <typename U>
    struct DimensionUnit
    {
      using type = U;
    };

    template <CompositeUnitEnum U>
    struct DimensionUnit<U>
    {
      using type = std::tuple_element_t<0, typename UnitTraits<U>::Composite>;
    };

    /// @brief Consumes the next token as @p literal, clamped if its range says so, unless it's out of range.
    template <typename TLiteral>
    KRYS_NODISCARD Maybe<TLiteral> ConsumeAs(TokenRange &tokens, TLiteral literal) noexcept
    {
      constexpr auto ClampOptions = TLiteral::Range.ClampOptions;
      if constexpr (ClampOptions == RangeClampOptions::ClampLower
                    || ClampOptions == RangeClampOptions::ClampBoth)
      {
        literal.Value = std::max(literal.Value, TLiteral::Range.Min);
      }
      if constexpr (ClampOptions == RangeClampOptions::ClampUpper
                    || ClampOptions == RangeClampOptions::ClampBoth)
      {
        literal.Value = std::min(literal.Value, TLiteral::Range.Max);
      }

      if (!IsInRange(literal))
      {
        return null;
      }

      tokens.Discard();
      tokens.DiscardWhitespace();
      return literal;
    }
  }

  /// @brief Consumes a number with a unit.
  template <specified::Numeric T>
  struct DimensionConsumer
  {
    KRYS_NODISCARD static Maybe<typename T::Literal> Consume(TokenRange &tokens, PropertyParserState &state,
                                                             const AllowedSymbols &,
                                                             PropertyParserOptions options) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Dimension);

      const auto &token = tokens.Peek();
      const auto type = ParseUnitType(token.Unit());
      if constexpr (detail_number_definitions::IsLength<T>)
      {
        if (type == UnitType::QuirkyEm
            && !IsUASheetBehavior(options.OverrideParserMode.value_or(state.Context.Mode)))
        {
          return null;
        }
      }

      const auto unit =
        ToUnit<typename detail_number_definitions::DimensionUnit<typename T::UnitType>::type>(type);
      if (!unit)
      {
        return null;
      }
      return detail_number_definitions::ConsumeAs(tokens, typename T::Literal {*unit, token.NumericValue()});
    }
  };

  template <specified::Numeric T>
  struct PercentageConsumer
  {
    KRYS_NODISCARD static Maybe<typename T::Literal> Consume(TokenRange &tokens, PropertyParserState &,
                                                             const AllowedSymbols &,
                                                             PropertyParserOptions) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Percentage);

      return detail_number_definitions::ConsumeAs(
        tokens, typename T::Literal {T::UnitType::Percentage, tokens.Peek().NumericValue()});
    }
  };

  /// @brief Consumes a `<number>` or an `<integer>`.
  template <specified::Numeric T>
  struct NumberConsumer
  {
    KRYS_NODISCARD static Maybe<typename T::Literal> Consume(TokenRange &tokens, PropertyParserState &,
                                                             const AllowedSymbols &,
                                                             PropertyParserOptions) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Number);

      if constexpr (T::Kind == NumericKind::Integer)
      {
        if (tokens.Peek().NumericValueType() != NumericValueType::Integer)
        {
          return null;
        }
      }
      return detail_number_definitions::ConsumeAs(
        tokens, typename T::Literal {T::UnitTraits::Canonical, tokens.Peek().NumericValue()});
    }
  };

  /// @brief Consumes a length or an angle without a unit, where that's allowed.
  template <specified::Numeric T>
  struct UnitlessConsumer
  {
    KRYS_NODISCARD static Maybe<typename T::Literal> Consume(TokenRange &tokens, PropertyParserState &state,
                                                             const AllowedSymbols &,
                                                             PropertyParserOptions options) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Number);

      const auto value = tokens.Peek().NumericValue();
      if (!IsAllowed(value, state, options))
      {
        return null;
      }
      return detail_number_definitions::ConsumeAs(tokens,
                                                  typename T::Literal {T::UnitTraits::Canonical, value});
    }

  private:
    KRYS_NODISCARD static bool IsAllowed(double value, const PropertyParserState &state,
                                         const PropertyParserOptions &options) noexcept
    {
      constexpr bool IsLength = detail_number_definitions::IsLength<T>;

      if (!value
          && (IsLength ? options.UnitlessZeroLength : options.UnitlessZeroAngle) == AllowUnitlessZero::Yes)
      {
        return true;
      }

      const auto mode = options.OverrideParserMode.value_or(state.Context.Mode);
      if (IsUnitlessValueParsingForcedForMode(mode))
      {
        return true;
      }
      return IsLength && mode == ParserMode::HTMLQuirks && AcceptsQuirkyLength(state.CurrentProperty);
    }
  };

  /// @brief Consumes `calc()` and the other math functions.
  template <specified::Numeric T>
  struct CalcConsumer
  {
    KRYS_NODISCARD static Maybe<typename T::Calc> Consume(TokenRange &tokens, PropertyParserState &state,
                                                          AllowedSymbols symbolsAllowed,
                                                          PropertyParserOptions options) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Function);

      auto rangeCopy = tokens;
      if (auto value = specified::calc::Value::Parse(rangeCopy, state, T::Kind, T::Range,
                                                     krys::move(symbolsAllowed), options))
      {
        tokens = rangeCopy;
        return typename T::Calc {*value};
      }

      return null;
    }
  };

  template <typename U, Range R>
  requires OneOf<U, IntegerUnit, NumberUnit>
  struct ConsumerDefinition<specified::PrimitiveNumeric<U, R>>
  {
    using FunctionToken = CalcConsumer<specified::PrimitiveNumeric<U, R>>;
    using NumberToken = NumberConsumer<specified::PrimitiveNumeric<U, R>>;
  };

  template <Range R>
  struct ConsumerDefinition<specified::Percentage<R>>
  {
    using FunctionToken = CalcConsumer<specified::Percentage<R>>;
    using PercentageToken = PercentageConsumer<specified::Percentage<R>>;
  };

  template <typename U, Range R>
  requires OneOf<U, FlexUnit, FrequencyUnit, ResolutionUnit, TimeUnit>
  struct ConsumerDefinition<specified::PrimitiveNumeric<U, R>>
  {
    using FunctionToken = CalcConsumer<specified::PrimitiveNumeric<U, R>>;
    using DimensionToken = DimensionConsumer<specified::PrimitiveNumeric<U, R>>;
  };

  template <typename U, Range R>
  requires OneOf<U, AngleUnit, LengthUnit>
  struct ConsumerDefinition<specified::PrimitiveNumeric<U, R>>
  {
    using FunctionToken = CalcConsumer<specified::PrimitiveNumeric<U, R>>;
    using DimensionToken = DimensionConsumer<specified::PrimitiveNumeric<U, R>>;
    using NumberToken = UnitlessConsumer<specified::PrimitiveNumeric<U, R>>;
  };

  template <typename U, Range R>
  requires OneOf<U, AnglePercentageUnit, LengthPercentageUnit>
  struct ConsumerDefinition<specified::PrimitiveNumeric<U, R>>
  {
    using FunctionToken = CalcConsumer<specified::PrimitiveNumeric<U, R>>;
    using DimensionToken = DimensionConsumer<specified::PrimitiveNumeric<U, R>>;
    using PercentageToken = PercentageConsumer<specified::PrimitiveNumeric<U, R>>;
    using NumberToken = UnitlessConsumer<specified::PrimitiveNumeric<U, R>>;
  };
}
