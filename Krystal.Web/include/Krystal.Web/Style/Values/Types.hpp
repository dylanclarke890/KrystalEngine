/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Generic/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Generic/RangeLike.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TraverseSubresourcesIn.hpp"
#include <tuple>
#include <utility>

namespace krys
{
  enum class CompositeOperation : uint8;
}

namespace krys::web
{
  struct BlendingContext;
  class Element;
  class RenderStyle;
}

namespace krys::web::css
{
  class ToLengthConversionData;
}

namespace krys::web::css::lerp
{
  struct Context;
}

namespace krys::web::style
{
  class BuilderState;

#pragma region ToPlatform

  /// @brief All leaf types must implement the following:
  ///
  /// template<>
  /// struct krys::web::style::ToPlatform<StyleType>
  /// {
  ///   PlatformType operator()(const StyleType&) noexcept;
  /// };
  template <typename StyleType>
  struct ToPlatform;

  struct ToPlatformInvoker
  {
    template <typename StyleType, typename... Rest>
    KRYS_NODISCARD decltype(auto) operator()(const StyleType &value, Rest &&...rest) const noexcept
    {
      return ToPlatform<StyleType> {}(value, std::forward<Rest>(rest)...);
    }
  };

  constexpr ToPlatformInvoker ConvertToPlatform {};

#pragma endregion

#pragma region Evaluation

  /// @brief Types that want to participate in evaluation overloading must specialize the following interface:
  ///
  /// template<>
  /// struct krys::web::style::Evaluation<StyleType>
  /// {
  ///   decltype(auto) operator()(const StyleType&, ...) noexcept;
  /// };
  template <typename, typename>
  struct Evaluation;

  template <typename StyleType, typename Result, typename T1>
  concept HasTwoParameterEvaluate =
    requires { Evaluation<StyleType, Result> {}(std::declval<const StyleType &>(), std::declval<T1>()); };

  template <typename StyleType, typename Result, typename T1, typename T2>
  concept HasThreeParameterEvaluate = requires {
    Evaluation<StyleType, Result> {}(std::declval<const StyleType &>(), std::declval<T1>(),
                                     std::declval<T2>());
  };

  template <typename Result>
  struct EvaluationInvoker
  {
    template <typename StyleType>
    KRYS_NODISCARD Result operator()(const StyleType &value) const noexcept
    {
      return Evaluation<StyleType, Result> {}(value);
    }

    template <typename StyleType, typename T1>
    KRYS_NODISCARD Result operator()(const StyleType &value, T1 &&t1) const noexcept
    {
      if constexpr (HasTwoParameterEvaluate<StyleType, Result, T1>)
      {
        return Evaluation<StyleType, Result> {}(value, std::forward<T1>(t1));
      }
      else
      {
        return operator()(value);
      }
    }

    template <typename StyleType, typename T1, typename T2>
    KRYS_NODISCARD Result operator()(const StyleType &value, T1 &&t1, T2 &&t2) const noexcept
    {
      if constexpr (HasThreeParameterEvaluate<StyleType, Result, T1, T2>)
      {
        return Evaluation<StyleType, Result> {}(value, std::forward<T1>(t1), std::forward<T2>(t2));
      }
      else
      {
        return operator()(value, std::forward<T1>(t1));
      }
    }
  };

  template <typename Result>
  constexpr EvaluationInvoker<Result> Evaluate {};

  // Constrained for `TreatAsVariantLike`.
  template <css::VariantLike StyleType, typename Result>
  struct Evaluation<StyleType, Result>
  {
    template <typename... Rest>
    KRYS_NODISCARD Result operator()(const StyleType &value, Rest &&...rest) noexcept
    {
      return krys::SwitchOn(value, [&](const auto &alternative)
                            { return Evaluate<Result>(alternative, std::forward<Rest>(rest)...); });
    }
  };

  // Specialization for `css::TupleLike` (wrapper).
  template <css::TupleLike StyleType, typename Result>
  requires(std::tuple_size_v<StyleType> == 1)
  struct Evaluation<StyleType, Result>
  {
    template <typename... Rest>
    KRYS_NODISCARD Result operator()(const StyleType &value, Rest &&...rest) noexcept
    {
      return Evaluate<Result>(get<0>(value), std::forward<Rest>(rest)...);
    }
  };

#pragma endregion
}
