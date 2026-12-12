/*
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

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Units/UnitConcepts.hpp"
#include <tuple>

namespace krys::web::css
{
  // Forward declaration of NumericLiteral needed to create a hard constraint for the IsNumericLiteral
  // concept below.
  template <typename, NumericRange>
  struct NumericLiteral;

  /// @brief Concept for use in generic contexts to filter on numeric literals.
  template <typename T>
  concept IsNumericLiteral = DerivedFrom<T, NumericLiteral<typename T::UnitType, T::Range>>;
}

namespace krys::web::css::specified
{
  /// @brief Concept for use in generic contexts to filter on Constant keyword CSS types.
  template <typename Keyword>
  concept PrimitiveKeyword = SameType<Keyword, KeywordValueConstant<Keyword::Value>>;

  // Forward declaration of PrimitiveNumeric needed to create a hard constraint for the Numeric concept
  // below.
  template <typename, NumericRange>
  struct PrimitiveNumeric;

  /// @brief Concept for use in generic contexts to filter on all numeric CSS types.
  template <typename T>
  concept Numeric = VariantLike<T> && DerivedFrom<T, PrimitiveNumeric<typename T::UnitType, T::Range>>;

  /// @brief Concept for use in generic contexts to filter on non-composite numeric CSS types.
  template <typename T>
  concept NonCompositeNumeric = Numeric<T> && (!CompositeUnitEnum<typename T::UnitType>);

  /// @brief Concept for use in generic contexts to filter on dimension-percentage numeric CSS types.
  template <typename T>
  concept DimensionPercentageNumeric = Numeric<T> && CompositeUnitEnum<typename T::UnitType>;

  // Forward declaration of UnevaluatedCalc needed to create a hard constraint for the Calc concept below.
  template <IsNumericLiteral>
  struct UnevaluatedCalc;

  /// @brief Concept for use in generic contexts to filter on UnevaluatedCalc CSS types.
  template <typename T>
  concept Calc = SameType<T, UnevaluatedCalc<typename T::Literal>>;
}
