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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Token.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/AllowedSymbols.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumeric.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::css
{
  template <typename>
  struct ConsumerDefinition;

  /// @brief Used to check that a specialization of ConsumerDefinition exists.
  struct HasConsumerDefinition
  {
  private:
    template <typename T, typename U = decltype(ConsumerDefinition<T> {})>
    KRYS_NODISCARD constexpr static bool Exists(int) noexcept
    {
      return true;
    }

    template <typename T>
    KRYS_NODISCARD constexpr static bool Exists(char) noexcept
    {
      return false;
    }

  public:
    template <typename T>
    KRYS_NODISCARD constexpr static bool Check() noexcept
    {
      return Exists<T>(0);
    }
  };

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

  /// @brief Shared validator for types dimensional types that need to canonicalize to support range
  /// constraints other than 0 and +/-∞.
  template <typename Raw, typename F>
  KRYS_NODISCARD bool IsValidDimensionValue(Raw raw, F functor) noexcept
  {
    if (std::isinf(raw.Value))
    {
      return false;
    }

    if constexpr (raw.Range.Min == -Range::Inf && raw.Range.Max == Range::Inf)
    {
      return true;
    }
    else if constexpr (raw.Range.Min == 0 && raw.Range.Max == Range::Inf)
    {
      return raw.Value >= 0;
    }
    else if constexpr (raw.Range.Min == -Range::Inf && raw.Range.Max == 0)
    {
      return raw.Value <= 0;
    }
    else
    {
      return functor();
    }
  }

  /// @brief Shared validator for types that only support 0 and +/-∞ as valid range constraints.
  template <typename Raw>
  KRYS_NODISCARD bool IsValidNonCanonicalizableDimensionValue(Raw raw) noexcept
  {
    if (std::isinf(raw.Value))
    {
      return false;
    }

    if constexpr (raw.Range.Min == -Range::Inf && raw.Range.Max == Range::Inf)
    {
      return true;
    }
    else if constexpr (raw.Range.Min == 0 && raw.Range.Max == Range::Inf)
    {
      return raw.Value >= 0;
    }
    else if constexpr (raw.Range.Min == -Range::Inf && raw.Range.Max == 0)
    {
      return raw.Value <= 0;
    }
  }

  /// @brief Shared validator for types that always have their value in canonical units (number, percentage,
  /// flex).
  template <typename Raw>
  KRYS_NODISCARD bool IsValidCanonicalValue(Raw raw) noexcept
  {
    if (std::isinf(raw.Value))
    {
      return false;
    }

    if constexpr (raw.Range.Min == -Range::Inf && raw.Range.Max == Range::Inf)
    {
      return true;
    }
    else if constexpr (raw.Range.Max == Range::Inf)
    {
      return raw.Value >= raw.Range.Min;
    }
    else if constexpr (raw.Range.Min == -Range::Inf)
    {
      return raw.Value <= raw.Range.Max;
    }
    else
    {
      return raw.Value >= raw.Range.Min && raw.Value <= raw.Range.Max;
    }
  }

  /// @brief Shared clamping utility.
  template <typename Raw>
  KRYS_NODISCARD Raw PerformParseTimeClamp(Raw raw) noexcept
  {
    static_assert(raw.Range.ClampOptions != RangeClampOptions::Default);

    if constexpr (raw.Range.ClampOptions == RangeClampOptions::ClampLower)
    {
      return {std::max<typename Raw::ResolvedValueType>(raw.Value, raw.Range.Min)};
    }
    else if constexpr (raw.Range.ClampOptions == RangeClampOptions::ClampUpper)
    {
      return {std::min<typename Raw::ResolvedValueType>(raw.Value, raw.Range.Max)};
    }
    else if constexpr (raw.Range.ClampOptions == RangeClampOptions::ClampBoth)
    {
      return {std::clamp<typename Raw::ResolvedValueType>(raw.Value, raw.Range.Min, raw.Range.Max)};
    }
  }

  // Shared consumer for `Dimension` tokens.
  template <typename Primitive, typename Validator>
  struct DimensionConsumer
  {
    constexpr static TokenType TokenType = TokenType::Dimension;

    KRYS_NODISCARD static Maybe<typename Primitive::Raw> Consume(TokenRange &tokens,
                                                                 PropertyParserState &state,
                                                                 const AllowedSymbols &,
                                                                 PropertyParserOptions options) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Dimension);

      auto &token = tokens.Peek();

      auto validatedUnit = Validator::Validate(ParseUnitType(token.Unit()), state, options);
      if (!validatedUnit)
      {
        return null;
      }

      auto rawValue = typename Primitive::Raw {*validatedUnit, token.NumericValue()};

      if constexpr (Primitive::Raw::Range.ClampOptions != RangeClampOptions::Default)
      {
        rawValue = PerformParseTimeClamp(rawValue);
      }

      if (!Validator::IsValid(rawValue, options))
      {
        return null;
      }

      tokens.Discard();
      tokens.DiscardWhitespace();

      return rawValue;
    }
  };

  // Shared consumer for `Percentage` tokens.
  template <typename Primitive, typename Validator, auto Unit>
  struct PercentageConsumer
  {
    constexpr static TokenType TokenType = TokenType::Percentage;

    KRYS_NODISCARD static Maybe<typename Primitive::Raw> Consume(TokenRange &tokens, PropertyParserState &,
                                                                 const AllowedSymbols &,
                                                                 PropertyParserOptions options) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Percentage);

      auto rawValue = typename Primitive::Raw {Unit, tokens.Peek().NumericValue()};

      if constexpr (Primitive::Raw::Range.ClampOptions != RangeClampOptions::Default)
      {
        rawValue = PerformParseTimeClamp(rawValue);
      }

      if (!Validator::IsValid(rawValue, options))
      {
        return null;
      }

      tokens.Discard();
      tokens.DiscardWhitespace();

      return rawValue;
    }
  };

  // Shared consumer for `Number` tokens.
  template <typename Primitive, typename Validator>
  struct NumberConsumer
  {
    constexpr static TokenType TokenType = TokenType::Number;

    KRYS_NODISCARD static Maybe<typename Primitive::Raw> Consume(TokenRange &tokens, PropertyParserState &,
                                                                 const AllowedSymbols &,
                                                                 PropertyParserOptions options) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Number);

      auto rawValue = typename Primitive::Raw {NumberUnit::Number, tokens.Peek().NumericValue()};

      if constexpr (Primitive::Raw::Range.ClampOptions != RangeClampOptions::Default)
      {
        rawValue = PerformParseTimeClamp(rawValue);
      }

      if (!Validator::IsValid(rawValue, options))
      {
        return null;
      }

      tokens.Discard();
      tokens.DiscardWhitespace();

      return rawValue;
    }
  };

  // Shared consumer for `Number` tokens for use by dimensional primitives that support "unitless" values.
  template <typename Primitive, typename Validator, auto Unit>
  struct NumberConsumerForUnitlessValues
  {
    constexpr static TokenType TokenType = TokenType::Number;

    KRYS_NODISCARD static Maybe<typename Primitive::Raw> Consume(TokenRange &tokens,
                                                                 PropertyParserState &state,
                                                                 const AllowedSymbols &,
                                                                 PropertyParserOptions options) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Number);

      auto numericValue = tokens.Peek().NumericValue();
      if (!Validator::ShouldAcceptUnitlessValue(numericValue, state, options))
      {
        return null;
      }

      auto rawValue = typename Primitive::Raw {Unit, numericValue};

      if constexpr (Primitive::Raw::Range.ClampOptions != RangeClampOptions::Default)
      {
        rawValue = PerformParseTimeClamp(rawValue);
      }

      if (!Validator::IsValid(rawValue, options))
      {
        return null;
      }

      tokens.Discard();
      tokens.DiscardWhitespace();

      return rawValue;
    }
  };

  // Shared consumer for `Function` tokens that processes `calc()` for the provided primitive.
  template <typename Primitive>
  struct FunctionConsumerForCalcValues
  {
    constexpr static TokenType TokenType = TokenType::Function;

    KRYS_NODISCARD static Maybe<typename Primitive::Calc> Consume(TokenRange &tokens,
                                                                  PropertyParserState &state,
                                                                  AllowedSymbols symbolsAllowed,
                                                                  PropertyParserOptions options) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Function);

      auto rangeCopy = tokens;
      if (auto value = css::specified::calc::Value::Parse(
            rangeCopy, state, Primitive::Category, Primitive::Range, krys::move(symbolsAllowed), options))
      {
        tokens = rangeCopy;
        return typename Primitive::Calc {*value};
      }

      return null;
    }
  };

  template <typename T>
  struct KeywordConsumer
  {
    constexpr static TokenType TokenType = TokenType::Ident;

    KRYS_NODISCARD static Maybe<T> Consume(TokenRange &tokens, PropertyParserState &, const AllowedSymbols &,
                                           PropertyParserOptions) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Ident);

      if (tokens.Peek().ValueId() == T::Value)
      {
        tokens.Discard();
        tokens.DiscardWhitespace();

        return T {};
      }

      return null;
    }
  };
}
