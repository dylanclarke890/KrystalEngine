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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Syntax/Token.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/Range.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsingOptions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedConsumer.hpp"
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

  namespace detail
  {
    /// @brief The units of @p U's dimensions, without its percentages.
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
  }

  /// @brief A number: written out, or as a `calc()` or another math function.
  template <specified::Numeric T>
  struct SpecifiedConsumer<T>
  {
  private:
    using Unit = typename T::UnitType;
    using Literal = typename T::Literal;

    constexpr static bool IsLength =
      T::Kind == NumericKind::Length || T::Kind == NumericKind::LengthPercentage;
    constexpr static bool IsAngle = T::Kind == NumericKind::Angle || T::Kind == NumericKind::AnglePercentage;
    /// @brief Whether it's a `<number>` or an `<integer>`.
    constexpr static bool IsNumber = OneOf<Unit, IntegerUnit, NumberUnit>;
    constexpr static bool IsPercentage = SameType<Unit, PercentageUnit>;

  public:
    KRYS_NODISCARD static Maybe<T> Consume(TokenRange &tokens, PropertyParserState &state,
                                           const NumberParsingOptions &options,
                                           const AllowedSymbols &symbols) noexcept
    {
      switch (tokens.Peek().Type())
      {
        case TokenType::Function: return ConsumeCalc(tokens, state, options, symbols);
        case TokenType::Number:
          if constexpr (IsNumber || IsLength || IsAngle)
          {
            return ConsumeNumber(tokens, state, options);
          }
          break;
        case TokenType::Percentage:
          if constexpr (IsPercentage || CompositeUnitEnum<Unit>)
          {
            return ConsumeAs(tokens, Literal {Unit::Percentage, tokens.Peek().NumericValue()});
          }
          break;
        case TokenType::Dimension:
          if constexpr (!IsNumber && !IsPercentage)
          {
            return ConsumeDimension(tokens, state, options);
          }
          break;
        default: break;
      }
      return null;
    }

  private:
    KRYS_NODISCARD static Maybe<T> ConsumeCalc(TokenRange &tokens, PropertyParserState &state,
                                               const NumberParsingOptions &options,
                                               const AllowedSymbols &symbols) noexcept
    {
      auto rangeCopy = tokens;
      auto value = specified::calc::Value::Parse(rangeCopy, state, T::Kind, T::Range, symbols, options);
      if (!value)
      {
        return null;
      }

      tokens = rangeCopy;
      return T {typename T::Calc {*value}};
    }

    /// @brief A `<number>` or an `<integer>`, or a length or an angle without a unit where that's allowed.
    KRYS_NODISCARD static Maybe<T> ConsumeNumber(TokenRange &tokens, const PropertyParserState &state,
                                                 const NumberParsingOptions &options) noexcept
    {
      const auto &token = tokens.Peek();
      if constexpr (T::Kind == NumericKind::Integer)
      {
        if (token.NumericValueType() != NumericValueType::Integer)
        {
          return null;
        }
      }
      if constexpr (!IsNumber)
      {
        if (!AllowsUnitless(token.NumericValue(), state, options))
        {
          return null;
        }
      }
      return ConsumeAs(tokens, Literal {T::UnitTraits::Canonical, token.NumericValue()});
    }

    KRYS_NODISCARD static bool AllowsUnitless(double value, const PropertyParserState &state,
                                              const NumberParsingOptions &options) noexcept
    {
      if (!value && (IsLength ? options.AllowUnitlessZeroLength : options.AllowUnitlessZeroAngle))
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

    KRYS_NODISCARD static Maybe<T> ConsumeDimension(TokenRange &tokens, const PropertyParserState &state,
                                                    const NumberParsingOptions &options) noexcept
    {
      const auto &token = tokens.Peek();
      const auto type = ParseUnitType(token.Unit());
      if constexpr (IsLength)
      {
        if (type == UnitType::QuirkyEm
            && !IsUASheetBehavior(options.OverrideParserMode.value_or(state.Context.Mode)))
        {
          return null;
        }
      }

      const auto unit = ToUnit<typename detail::DimensionUnit<Unit>::type>(type);
      if (!unit)
      {
        return null;
      }
      return ConsumeAs(tokens, Literal {*unit, token.NumericValue()});
    }

    /// @brief Consumes the next token as @p literal, clamped if its range says so, unless it's out of range.
    KRYS_NODISCARD static Maybe<T> ConsumeAs(TokenRange &tokens, Literal literal) noexcept
    {
      constexpr auto ClampOptions = Literal::Range.ClampOptions;
      if constexpr (ClampOptions == RangeClampOptions::ClampLower
                    || ClampOptions == RangeClampOptions::ClampBoth)
      {
        literal.Value = std::max(literal.Value, Literal::Range.Min);
      }
      if constexpr (ClampOptions == RangeClampOptions::ClampUpper
                    || ClampOptions == RangeClampOptions::ClampBoth)
      {
        literal.Value = std::min(literal.Value, Literal::Range.Max);
      }

      if (!IsInRange(literal))
      {
        return null;
      }

      tokens.DiscardIncludingWhitespace();
      return T {literal};
    }
  };
}
