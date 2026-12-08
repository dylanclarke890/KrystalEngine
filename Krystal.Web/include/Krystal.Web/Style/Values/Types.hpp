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
#include "Krystal.Web/Css/Values/Internals/Conversions.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/SymbolTable.hpp"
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

namespace krys::web::style::interpolation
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

#pragma region Blending

  /// @brief All non-tuple-like leaf types must specialize `Blending` with the following member functions:
  ///
  /// template<>
  /// struct krys::web::style::Blending<StyleType>
  /// {
  ///   [optional default=(a==b)] bool Equals(const StyleType&, const StyleType&) noexcept;
  ///
  ///   [optional default=true] bool CanBlend(const StyleType&, const StyleType&) noexcept;
  ///
  ///   [optional default=false] bool RequiresInterpolationForAccumulativeIteration(const StyleType&, const
  ///                                                                               StyleType&) noexcept;
  ///
  ///   StyleType Blend(const StyleType&, const StyleType&, const [BlendingContext|interpolation::Context]&)
  ///   noexcept;
  /// };
  ///
  /// or, if a RenderStyle is needed for blending:
  ///
  /// template<>
  /// struct krys::web::style::Blending<StyleType>
  /// {
  ///   [optional default=(a==b)] bool Equals(const StyleType&, const StyleType&, const RenderStyle&, const
  ///                                         RenderStyle&) noexcept;
  ///
  ///   [optional default=true] bool CanBlend(const StyleType&, const StyleType&,  const RenderStyle&, const
  ///                                         RenderStyle&) noexcept;
  ///
  ///   [optional default=false] bool RequiresInterpolationForAccumulativeIteration(
  ///       const StyleType&, const StyleType&, const RenderStyle&, const RenderStyle&) noexcept;
  ///
  ///   StyleType Blend(
  ///       const StyleType&, const StyleType&, const RenderStyle&, const RenderStyle&, const
  ///       [BlendingContext|interpolation::Context]&
  ///   ) noexcept;
  /// };
  template <typename>
  struct Blending;

  template <typename StyleType>
  concept HasEqualsForBlendingWithoutRenderStyle = requires {
    {
      Blending<StyleType> {}.Equals(std::declval<const StyleType &>(), std::declval<const StyleType &>())
    } -> SameType<bool>;
  };

  template <typename StyleType>
  concept HasEqualsForBlendingWithRenderStyle = requires {
    {
      Blending<StyleType> {}.Equals(std::declval<const StyleType &>(), std::declval<const StyleType &>(),
                                    std::declval<const RenderStyle &>(), std::declval<const RenderStyle &>())
    } -> SameType<bool>;
  };

  template <typename StyleType>
  concept HasCanBlendWithoutRenderStyleAndWithoutCompositeOperation = requires {
    {
      Blending<StyleType> {}.CanBlend(std::declval<const StyleType &>(), std::declval<const StyleType &>())
    } -> SameType<bool>;
  };

  template <typename StyleType>
  concept HasCanBlendWithRenderStyleAndWithoutCompositeOperation = requires {
    {
      Blending<StyleType> {}.CanBlend(std::declval<const StyleType &>(), std::declval<const StyleType &>(),
                                      std::declval<const RenderStyle &>(),
                                      std::declval<const RenderStyle &>())
    } -> SameType<bool>;
  };

  template <typename StyleType>
  concept HasCanBlendWithoutRenderStyleAndWithCompositeOperation = requires {
    {
      Blending<StyleType> {}.CanBlend(std::declval<const StyleType &>(), std::declval<const StyleType &>(),
                                      std::declval<CompositeOperation>())
    } -> SameType<bool>;
  };

  template <typename StyleType>
  concept HasCanBlendWithRenderStyleAndWithCompositeOperation = requires {
    {
      Blending<StyleType> {}.CanBlend(std::declval<const StyleType &>(), std::declval<const StyleType &>(),
                                      std::declval<const RenderStyle &>(),
                                      std::declval<const RenderStyle &>(), std::declval<CompositeOperation>())
    } -> SameType<bool>;
  };

  template <typename StyleType>
  concept HasRequiresInterpolationForAccumulativeIterationWithoutRenderStyle = requires {
    {
      Blending<StyleType> {}.RequiresInterpolationForAccumulativeIteration(std::declval<const StyleType &>(),
                                                                           std::declval<const StyleType &>())
    } -> SameType<bool>;
  };

  template <typename StyleType>
  concept HasRequiresInterpolationForAccumulativeIterationWithRenderStyle = requires {
    {
      Blending<StyleType> {}.RequiresInterpolationForAccumulativeIteration(
        std::declval<const StyleType &>(), std::declval<const StyleType &>(),
        std::declval<const RenderStyle &>(), std::declval<const RenderStyle &>())
    } -> SameType<bool>;
  };

  template <typename StyleType>
  concept HasBlendWithRenderStyleAndWithInterpolationContext = requires {
    {
      Blending<StyleType> {}.Blend(std::declval<const StyleType &>(), std::declval<const StyleType &>(),
                                   std::declval<const RenderStyle &>(), std::declval<const RenderStyle &>(),
                                   std::declval<const interpolation::Context &>())
    } -> SameType<StyleType>;
  };

  template <typename StyleType>
  concept HasBlendWithRenderStyleAndWithBlendingContext = requires {
    {
      Blending<StyleType> {}.Blend(std::declval<const StyleType &>(), std::declval<const StyleType &>(),
                                   std::declval<const RenderStyle &>(), std::declval<const RenderStyle &>(),
                                   std::declval<const BlendingContext &>())
    } -> SameType<StyleType>;
  };

  struct EqualsForBlendingInvoker
  {
    template <typename StyleType>
    KRYS_NODISCARD bool operator()(const StyleType &a, const StyleType &b) const noexcept
    {
      if constexpr (HasEqualsForBlendingWithoutRenderStyle<StyleType>)
      {
        return Blending<StyleType> {}.Equals(a, b);
      }
      else
      {
        return a == b;
      }
    }

    template <typename StyleType>
    KRYS_NODISCARD bool operator()(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                   const RenderStyle &bStyle) const noexcept
    {
      if constexpr (HasEqualsForBlendingWithRenderStyle<StyleType>)
      {
        return Blending<StyleType> {}.Equals(a, b, aStyle, bStyle);
      }
      else
      {
        return this->operator()(a, b);
      }
    }
  };

  constexpr EqualsForBlendingInvoker EqualsForBlending {};

  struct CanBlendInvoker
  {
    template <typename StyleType>
    KRYS_NODISCARD bool operator()(const StyleType &a, const StyleType &b) const noexcept
    {
      if constexpr (HasCanBlendWithoutRenderStyleAndWithoutCompositeOperation<StyleType>)
      {
        return Blending<StyleType> {}.CanBlend(a, b);
      }
      else
      {
        return true;
      }
    }

    template <typename StyleType>
    KRYS_NODISCARD bool operator()(const StyleType &a, const StyleType &b,
                                   CompositeOperation compositeOperation) const noexcept
    {
      if constexpr (HasCanBlendWithoutRenderStyleAndWithCompositeOperation<StyleType>)
      {
        return Blending<StyleType> {}.CanBlend(a, b, compositeOperation);
      }
      else
      {
        return this->operator()(a, b);
      }
    }

    template <typename StyleType>
    KRYS_NODISCARD bool operator()(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                   const RenderStyle &bStyle) const noexcept
    {
      if constexpr (HasCanBlendWithRenderStyleAndWithoutCompositeOperation<StyleType>)
      {
        return Blending<StyleType> {}.CanBlend(a, b, aStyle, bStyle);
      }
      else
      {
        return this->operator()(a, b);
      }
    }

    template <typename StyleType>
    KRYS_NODISCARD bool operator()(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                   const RenderStyle &bStyle,
                                   CompositeOperation compositeOperation) const noexcept
    {
      if constexpr (HasCanBlendWithRenderStyleAndWithCompositeOperation<StyleType>)
      {
        return Blending<StyleType> {}.CanBlend(a, b, aStyle, bStyle, compositeOperation);
      }
      else if constexpr (HasCanBlendWithRenderStyleAndWithoutCompositeOperation<StyleType>)
      {
        return Blending<StyleType> {}.CanBlend(a, b, aStyle, bStyle);
      }
      else if constexpr (HasCanBlendWithoutRenderStyleAndWithCompositeOperation<StyleType>)
      {
        return Blending<StyleType> {}.CanBlend(a, b, compositeOperation);
      }
      else
      {
        return this->operator()(a, b);
      }
    }
  };

  constexpr CanBlendInvoker CanBlend {};

  struct RequiresInterpolationForAccumulativeIterationInvoker
  {
    template <typename StyleType>
    KRYS_NODISCARD bool operator()(const StyleType &a, const StyleType &b) const noexcept
    {
      if constexpr (HasRequiresInterpolationForAccumulativeIterationWithoutRenderStyle<StyleType>)
      {
        return Blending<StyleType> {}.RequiresInterpolationForAccumulativeIteration(a, b);
      }
      else
      {
        return false;
      }
    }

    template <typename StyleType>
    KRYS_NODISCARD bool operator()(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                   const RenderStyle &bStyle) const noexcept
    {
      if constexpr (HasRequiresInterpolationForAccumulativeIterationWithRenderStyle<StyleType>)
      {
        return Blending<StyleType> {}.RequiresInterpolationForAccumulativeIteration(a, b, aStyle, bStyle);
      }
      else
      {
        return this->operator()(a, b);
      }
    }
  };

  constexpr RequiresInterpolationForAccumulativeIterationInvoker
    RequiresInterpolationForAccumulativeIteration {};

  struct BlendInvoker
  {
    template <typename StyleType>
    KRYS_NODISCARD StyleType operator()(const StyleType &a, const StyleType &b,
                                        const interpolation::Context &context) const noexcept
    {
      return Blending<StyleType> {}.Blend(a, b, context);
    }

    template <typename StyleType>
    KRYS_NODISCARD StyleType operator()(const StyleType &a, const StyleType &b,
                                        const BlendingContext &context) const noexcept
    {
      return Blending<StyleType> {}.Blend(a, b, context);
    }

    template <typename StyleType>
    KRYS_NODISCARD StyleType operator()(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                        const RenderStyle &bStyle,
                                        const interpolation::Context &context) const noexcept
    {
      if constexpr (HasBlendWithRenderStyleAndWithInterpolationContext<StyleType>
                    || HasBlendWithRenderStyleAndWithBlendingContext<StyleType>)
      {
        return Blending<StyleType> {}.Blend(a, b, aStyle, bStyle, context);
      }
      else
      {
        return this->operator()(a, b, context);
      }
    }

    template <typename StyleType>
    KRYS_NODISCARD StyleType operator()(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                        const RenderStyle &bStyle,
                                        const BlendingContext &context) const noexcept
    {
      if constexpr (HasBlendWithRenderStyleAndWithBlendingContext<StyleType>)
      {
        return Blending<StyleType> {}.Blend(a, b, aStyle, bStyle, context);
      }
      else
      {
        return this->operator()(a, b, context);
      }
    }
  };

  constexpr BlendInvoker Blend {};

  // Utilities for blending

  template <typename StyleType>
  KRYS_NODISCARD bool EqualsForBlendingOnOptionalLike(const StyleType &a, const StyleType &b) noexcept
  {
    if (a && b)
    {
      return krys::web::style::EqualsForBlending(*a, *b);
    }

    return !a && !b;
  }

  template <typename StyleType>
  KRYS_NODISCARD bool EqualsForBlendingOnOptionalLike(const StyleType &a, const StyleType &b,
                                                      const RenderStyle &aStyle,
                                                      const RenderStyle &bStyle) noexcept
  {
    if (a && b)
    {
      return krys::web::style::EqualsForBlending(*a, *b, aStyle, bStyle);
    }

    return !a && !b;
  }

  template <typename StyleType>
  KRYS_NODISCARD bool CanBlendOnOptionalLike(const StyleType &a, const StyleType &b) noexcept
  {
    if (a && b)
    {
      return krys::web::style::CanBlend(*a, *b);
    }

    return !a && !b;
  }

  template <typename StyleType>
  KRYS_NODISCARD bool CanBlendOnOptionalLike(const StyleType &a, const StyleType &b,
                                             const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
  {
    if (a && b)
    {
      return krys::web::style::CanBlend(*a, *b, aStyle, bStyle);
    }

    return !a && !b;
  }

  template <typename StyleType>
  KRYS_NODISCARD bool RequiresInterpolationForAccumulativeIterationOnOptionalLike(const StyleType &a,
                                                                                  const StyleType &b) noexcept
  {
    if (a && b)
    {
      return krys::web::style::RequiresInterpolationForAccumulativeIteration(*a, *b);
    }

    return false;
  }

  template <typename StyleType>
  KRYS_NODISCARD bool RequiresInterpolationForAccumulativeIterationOnOptionalLike(
    const StyleType &a, const StyleType &b, const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
  {
    if (a && b)
    {
      return krys::web::style::RequiresInterpolationForAccumulativeIteration(*a, *b, aStyle, bStyle);
    }

    return false;
  }

  template <typename StyleType>
  KRYS_NODISCARD StyleType BlendOnOptionalLike(const StyleType &a, const StyleType &b,
                                               const auto &context) noexcept
  {
    if (a && b)
    {
      return krys::web::style::Blend(*a, *b, context);
    }

    return null;
  }

  template <typename StyleType>
  KRYS_NODISCARD StyleType BlendOnOptionalLike(const StyleType &a, const StyleType &b,
                                               const RenderStyle &aStyle, const RenderStyle &bStyle,
                                               const auto &context) noexcept
  {
    if (a && b)
    {
      return krys::web::style::Blend(*a, *b, aStyle, bStyle, context);
    }

    return null;
  }

  namespace detail
  {
    /// @brief Whether @p predicate holds for each pair of corresponding elements of @p a and @p b.
    template <typename TTupleLike>
    KRYS_NODISCARD constexpr bool AllOfTuplePairs(const TTupleLike &a, const TTupleLike &b,
                                                  const auto &predicate) noexcept
    {
      using std::get;
      return [&]<size_t... I>(std::index_sequence<I...>)
      {
        return (predicate(get<I>(a), get<I>(b)) && ...);
      }(std::make_index_sequence<std::tuple_size_v<TTupleLike>> {});
    }

    /// @brief Whether @p predicate holds for any pair of corresponding elements of @p a and @p b.
    template <typename TTupleLike>
    KRYS_NODISCARD constexpr bool AnyOfTuplePairs(const TTupleLike &a, const TTupleLike &b,
                                                  const auto &predicate) noexcept
    {
      using std::get;
      return [&]<size_t... I>(std::index_sequence<I...>)
      {
        return (predicate(get<I>(a), get<I>(b)) || ...);
      }(std::make_index_sequence<std::tuple_size_v<TTupleLike>> {});
    }

    /// @brief A `TTupleLike` built from @p transform of each pair of corresponding elements of @p a and @p b.
    template <typename TTupleLike>
    KRYS_NODISCARD constexpr TTupleLike TransformTuplePairs(const TTupleLike &a, const TTupleLike &b,
                                                            const auto &transform) noexcept
    {
      using std::get;
      return [&]<size_t... I>(std::index_sequence<I...>)
      {
        return TTupleLike {transform(get<I>(a), get<I>(b))...};
      }(std::make_index_sequence<std::tuple_size_v<TTupleLike>> {});
    }
  }

  template <typename StyleType>
  KRYS_NODISCARD auto EqualsForBlendingOnTupleLike(const StyleType &a, const StyleType &b) noexcept -> bool
  {
    return detail::AllOfTuplePairs(a, b, [&](const auto &x, const auto &y)
                                   { return krys::web::style::EqualsForBlending(x, y); });
  }

  template <typename StyleType>
  KRYS_NODISCARD auto EqualsForBlendingOnTupleLike(const StyleType &a, const StyleType &b,
                                                   const RenderStyle &aStyle,
                                                   const RenderStyle &bStyle) noexcept -> bool
  {
    return detail::AllOfTuplePairs(a, b, [&](const auto &x, const auto &y)
                                   { return krys::web::style::EqualsForBlending(x, y, aStyle, bStyle); });
  }

  template <typename StyleType>
  KRYS_NODISCARD auto CanBlendOnTupleLike(const StyleType &a, const StyleType &b) noexcept -> bool
  {
    return detail::AllOfTuplePairs(a, b, [&](const auto &x, const auto &y)
                                   { return krys::web::style::CanBlend(x, y); });
  }

  template <typename StyleType>
  KRYS_NODISCARD auto CanBlendOnTupleLike(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                          const RenderStyle &bStyle) noexcept -> bool
  {
    return detail::AllOfTuplePairs(a, b, [&](const auto &x, const auto &y)
                                   { return krys::web::style::CanBlend(x, y, aStyle, bStyle); });
  }

  template <typename StyleType>
  KRYS_NODISCARD auto RequiresInterpolationForAccumulativeIterationOnTupleLike(const StyleType &a,
                                                                               const StyleType &b) noexcept
    -> bool
  {
    return detail::AnyOfTuplePairs(
      a, b, [&](const auto &x, const auto &y)
      { return krys::web::style::RequiresInterpolationForAccumulativeIteration(x, y); });
  }

  template <typename StyleType>
  KRYS_NODISCARD auto
    RequiresInterpolationForAccumulativeIterationOnTupleLike(const StyleType &a, const StyleType &b,
                                                             const RenderStyle &aStyle,
                                                             const RenderStyle &bStyle) noexcept -> bool
  {
    return detail::AnyOfTuplePairs(
      a, b, [&](const auto &x, const auto &y)
      { return krys::web::style::RequiresInterpolationForAccumulativeIteration(x, y, aStyle, bStyle); });
  }

  template <typename StyleType>
  KRYS_NODISCARD auto BlendOnTupleLike(const StyleType &a, const StyleType &b, const auto &context) noexcept
    -> StyleType
  {
    return detail::TransformTuplePairs(a, b, [&](const auto &x, const auto &y)
                                       { return krys::web::style::Blend(x, y, context); });
  }

  template <typename StyleType>
  KRYS_NODISCARD auto BlendOnTupleLike(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                       const RenderStyle &bStyle, const auto &context) noexcept -> StyleType
  {
    return detail::TransformTuplePairs(a, b, [&](const auto &x, const auto &y)
                                       { return krys::web::style::Blend(x, y, aStyle, bStyle, context); });
  }

  // Constrained for `TreatAsOptionalLike`.
  template <css::OptionalLike StyleType>
  struct Blending<StyleType>
  {
    KRYS_NODISCARD constexpr bool Equals(const StyleType &a, const StyleType &b) noexcept
    {
      return EqualsForBlendingOnOptionalLike(a, b);
    }

    KRYS_NODISCARD constexpr bool Equals(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                         const RenderStyle &bStyle) noexcept
    {
      return EqualsForBlendingOnOptionalLike(a, b, aStyle, bStyle);
    }

    KRYS_NODISCARD constexpr bool CanBlend(const StyleType &a, const StyleType &b) noexcept
    {
      return CanBlendOnOptionalLike(a, b);
    }

    KRYS_NODISCARD constexpr bool CanBlend(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                           const RenderStyle &bStyle) noexcept
    {
      return CanBlendOnOptionalLike(a, b, aStyle, bStyle);
    }

    KRYS_NODISCARD constexpr bool RequiresInterpolationForAccumulativeIteration(const StyleType &a,
                                                                                const StyleType &b) noexcept
    {
      return RequiresInterpolationForAccumulativeIterationOnOptionalLike(a, b);
    }

    KRYS_NODISCARD constexpr bool RequiresInterpolationForAccumulativeIteration(
      const StyleType &a, const StyleType &b, const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
    {
      return RequiresInterpolationForAccumulativeIterationOnOptionalLike(a, b, aStyle, bStyle);
    }

    KRYS_NODISCARD StyleType Blend(const StyleType &a, const StyleType &b, const auto &context) noexcept
    {
      return BlendOnOptionalLike(a, b, context);
    }

    KRYS_NODISCARD StyleType Blend(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                   const RenderStyle &bStyle, const auto &context) noexcept
    {
      return BlendOnOptionalLike(a, b, aStyle, bStyle, context);
    }
  };

  // Constrained for `TreatAsTupleLike`.
  template <css::TupleLike StyleType>
  struct Blending<StyleType>
  {
    KRYS_NODISCARD constexpr bool Equals(const StyleType &a, const StyleType &b) noexcept
    {
      return EqualsForBlendingOnTupleLike(a, b);
    }

    KRYS_NODISCARD constexpr bool Equals(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                         const RenderStyle &bStyle) noexcept
    {
      return EqualsForBlendingOnTupleLike(a, b, aStyle, bStyle);
    }

    KRYS_NODISCARD constexpr bool CanBlend(const StyleType &a, const StyleType &b) noexcept
    {
      return CanBlendOnTupleLike(a, b);
    }

    KRYS_NODISCARD constexpr bool CanBlend(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                           const RenderStyle &bStyle) noexcept
    {
      return CanBlendOnTupleLike(a, b, aStyle, bStyle);
    }

    KRYS_NODISCARD constexpr bool RequiresInterpolationForAccumulativeIteration(const StyleType &a,
                                                                                const StyleType &b) noexcept
    {
      return RequiresInterpolationForAccumulativeIterationOnTupleLike(a, b);
    }

    KRYS_NODISCARD constexpr bool RequiresInterpolationForAccumulativeIteration(
      const StyleType &a, const StyleType &b, const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
    {
      return RequiresInterpolationForAccumulativeIterationOnTupleLike(a, b, aStyle, bStyle);
    }

    KRYS_NODISCARD StyleType Blend(const StyleType &a, const StyleType &b, const auto &context) noexcept
    {
      return BlendOnTupleLike(a, b, context);
    }

    KRYS_NODISCARD StyleType Blend(const StyleType &a, const StyleType &b, const RenderStyle &aStyle,
                                   const RenderStyle &bStyle, const auto &context) noexcept
    {
      return BlendOnTupleLike(a, b, aStyle, bStyle, context);
    }
  };

  // Specialization for `css::KeywordValueConstant`.
  template <css::ValueId C>
  struct Blending<css::KeywordValueConstant<C>>
  {
    KRYS_NODISCARD css::KeywordValueConstant<C>
      Blend(const css::KeywordValueConstant<C> &, const css::KeywordValueConstant<C> &, const auto &) noexcept
    {
      return {};
    }

    KRYS_NODISCARD css::KeywordValueConstant<C> Blend(const css::KeywordValueConstant<C> &,
                                                      const css::KeywordValueConstant<C> &,
                                                      const RenderStyle &, const RenderStyle &,
                                                      const auto &) noexcept
    {
      return {};
    }
  };

  // Specialization for `Variant`.
  template <typename... StyleTypes>
  struct Blending<Variant<StyleTypes...>>
  {
    KRYS_NODISCARD bool Equals(const Variant<StyleTypes...> &a, const Variant<StyleTypes...> &b) noexcept
    {
      return std::visit(krys::CreateVisitor([]<typename T>(const T &a, const T &b) -> bool
                                            { return krys::web::style::EqualsForBlending(a, b); },
                                            [](const auto &, const auto &) -> bool { return false; }),
                        a, b);
    }

    KRYS_NODISCARD bool Equals(const Variant<StyleTypes...> &a, const Variant<StyleTypes...> &b,
                               const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
    {
      return std::visit(
        krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> bool
                            { return krys::web::style::EqualsForBlending(a, b, aStyle, bStyle); },
                            [](const auto &, const auto &) -> bool { return false; }),
        a, b);
    }

    KRYS_NODISCARD bool CanBlend(const Variant<StyleTypes...> &a, const Variant<StyleTypes...> &b) noexcept
    {
      return std::visit(krys::CreateVisitor([]<typename T>(const T &a, const T &b) -> bool
                                            { return krys::web::style::CanBlend(a, b); },
                                            [](const auto &, const auto &) -> bool { return false; }),
                        a, b);
    }

    KRYS_NODISCARD bool CanBlend(const Variant<StyleTypes...> &a, const Variant<StyleTypes...> &b,
                                 const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
    {
      return std::visit(krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> bool
                                            { return krys::web::style::CanBlend(a, b, aStyle, bStyle); },
                                            [](const auto &, const auto &) -> bool { return false; }),
                        a, b);
    }

    KRYS_NODISCARD bool
      RequiresInterpolationForAccumulativeIteration(const Variant<StyleTypes...> &a,
                                                    const Variant<StyleTypes...> &b) noexcept
    {
      return std::visit(
        krys::CreateVisitor([]<typename T>(const T &a, const T &b) -> bool
                            { return krys::web::style::RequiresInterpolationForAccumulativeIteration(a, b); },
                            [](const auto &, const auto &) -> bool { return false; }),
        a, b);
    }

    KRYS_NODISCARD bool RequiresInterpolationForAccumulativeIteration(const Variant<StyleTypes...> &a,
                                                                      const Variant<StyleTypes...> &b,
                                                                      const RenderStyle &aStyle,
                                                                      const RenderStyle &bStyle) noexcept
    {
      return std::visit(
        krys::CreateVisitor(
          [&]<typename T>(const T &a, const T &b) -> bool
          { return krys::web::style::RequiresInterpolationForAccumulativeIteration(a, b, aStyle, bStyle); },
          [](const auto &, const auto &) -> bool { return false; }),
        a, b);
    }

    KRYS_NODISCARD Variant<StyleTypes...> Blend(const Variant<StyleTypes...> &a,
                                                const Variant<StyleTypes...> &b, const auto &context) noexcept
    {
      return std::visit(krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> Variant<StyleTypes...>
                                            { return krys::web::style::Blend(a, b, context); },
                                            [](const auto &, const auto &) -> Variant<StyleTypes...>
                                            { krys_unreachable(); }),
                        a, b);
    }

    KRYS_NODISCARD Variant<StyleTypes...> Blend(const Variant<StyleTypes...> &a,
                                                const Variant<StyleTypes...> &b, const RenderStyle &aStyle,
                                                const RenderStyle &bStyle, const auto &context) noexcept
    {
      return std::visit(
        krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> Variant<StyleTypes...>
                            { return krys::web::style::Blend(a, b, aStyle, bStyle, context); },
                            [](const auto &, const auto &) -> Variant<StyleTypes...> { krys_unreachable(); }),
        a, b);
    }
  };

  // Specialization for `css::SpaceSeparatedList`.
  template <typename StyleType, size_t InlineCapacity>
  struct Blending<css::SpaceSeparatedList<StyleType, InlineCapacity>>
  {
    KRYS_NODISCARD bool Equals(const css::SpaceSeparatedList<StyleType, InlineCapacity> &a,
                               const css::SpaceSeparatedList<StyleType, InlineCapacity> &b) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (!krys::web::style::EqualsForBlending(a[i], b[i]))
        {
          return false;
        }
      }

      return true;
    }

    KRYS_NODISCARD bool Equals(const css::SpaceSeparatedList<StyleType, InlineCapacity> &a,
                               const css::SpaceSeparatedList<StyleType, InlineCapacity> &b,
                               const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (!krys::web::style::EqualsForBlending(a[i], b[i], aStyle, bStyle))
        {
          return false;
        }
      }

      return true;
    }

    KRYS_NODISCARD bool CanBlend(const css::SpaceSeparatedList<StyleType, InlineCapacity> &a,
                                 const css::SpaceSeparatedList<StyleType, InlineCapacity> &b) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (!krys::web::style::CanBlend(a[i], b[i]))
        {
          return false;
        }
      }

      return true;
    }

    KRYS_NODISCARD bool CanBlend(const css::SpaceSeparatedList<StyleType, InlineCapacity> &a,
                                 const css::SpaceSeparatedList<StyleType, InlineCapacity> &b,
                                 const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (!krys::web::style::CanBlend(a[i], b[i], aStyle, bStyle))
        {
          return false;
        }
      }

      return true;
    }

    KRYS_NODISCARD bool RequiresInterpolationForAccumulativeIteration(
      const css::SpaceSeparatedList<StyleType, InlineCapacity> &a,
      const css::SpaceSeparatedList<StyleType, InlineCapacity> &b) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (krys::web::style::RequiresInterpolationForAccumulativeIteration(a[i], b[i]))
        {
          return true;
        }
      }

      return false;
    }

    KRYS_NODISCARD bool RequiresInterpolationForAccumulativeIteration(
      const css::SpaceSeparatedList<StyleType, InlineCapacity> &a,
      const css::SpaceSeparatedList<StyleType, InlineCapacity> &b, const RenderStyle &aStyle,
      const RenderStyle &bStyle) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (krys::web::style::RequiresInterpolationForAccumulativeIteration(a[i], b[i], aStyle, bStyle))
        {
          return true;
        }
      }

      return false;
    }

    KRYS_NODISCARD css::SpaceSeparatedList<StyleType, InlineCapacity>
      Blend(const css::SpaceSeparatedList<StyleType, InlineCapacity> &a,
            const css::SpaceSeparatedList<StyleType, InlineCapacity> &b, const auto &context) noexcept
    {
      auto size = a.size();
      typename css::SpaceSeparatedList<StyleType, InlineCapacity>::Container result;
      result.reserve(size);
      for (size_t i = 0uz; i < size; ++i)
      {
        result.push_back(krys::web::style::Blend(a[i], b[i], context));
      }
      return {krys::move(result)};
    }

    KRYS_NODISCARD css::SpaceSeparatedList<StyleType, InlineCapacity>
      Blend(const css::SpaceSeparatedList<StyleType, InlineCapacity> &a,
            const css::SpaceSeparatedList<StyleType, InlineCapacity> &b, const RenderStyle &aStyle,
            const RenderStyle &bStyle, const auto &context) noexcept
    {
      auto size = a.size();
      typename css::SpaceSeparatedList<StyleType, InlineCapacity>::Container result;

      result.reserve(size);
      for (size_t i = 0uz; i < size; ++i)
      {
        result.push_back(krys::web::style::Blend(a[i], b[i], aStyle, bStyle, context));
      }

      return {krys::move(result)};
    }
  };

  // Specialization for `css::CommaSeparatedList`.
  template <typename StyleType, size_t InlineCapacity>
  struct Blending<css::CommaSeparatedList<StyleType, InlineCapacity>>
  {
    KRYS_NODISCARD bool Equals(const css::CommaSeparatedList<StyleType, InlineCapacity> &a,
                               const css::CommaSeparatedList<StyleType, InlineCapacity> &b) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (!krys::web::style::EqualsForBlending(a[i], b[i]))
        {
          return false;
        }
      }

      return true;
    }

    KRYS_NODISCARD bool Equals(const css::CommaSeparatedList<StyleType, InlineCapacity> &a,
                               const css::CommaSeparatedList<StyleType, InlineCapacity> &b,
                               const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (!krys::web::style::EqualsForBlending(a[i], b[i], aStyle, bStyle))
        {
          return false;
        }
      }

      return true;
    }

    KRYS_NODISCARD bool CanBlend(const css::CommaSeparatedList<StyleType, InlineCapacity> &a,
                                 const css::CommaSeparatedList<StyleType, InlineCapacity> &b) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (!krys::web::style::CanBlend(a[i], b[i]))
        {
          return false;
        }
      }

      return true;
    }

    KRYS_NODISCARD bool CanBlend(const css::CommaSeparatedList<StyleType, InlineCapacity> &a,
                                 const css::CommaSeparatedList<StyleType, InlineCapacity> &b,
                                 const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (!krys::web::style::CanBlend(a[i], b[i], aStyle, bStyle))
        {
          return false;
        }
      }

      return true;
    }

    KRYS_NODISCARD bool RequiresInterpolationForAccumulativeIteration(
      const css::CommaSeparatedList<StyleType, InlineCapacity> &a,
      const css::CommaSeparatedList<StyleType, InlineCapacity> &b) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (krys::web::style::RequiresInterpolationForAccumulativeIteration(a[i], b[i]))
        {
          return true;
        }
      }

      return false;
    }

    KRYS_NODISCARD bool RequiresInterpolationForAccumulativeIteration(
      const css::CommaSeparatedList<StyleType, InlineCapacity> &a,
      const css::CommaSeparatedList<StyleType, InlineCapacity> &b, const RenderStyle &aStyle,
      const RenderStyle &bStyle) noexcept
    {
      if (a.size() != b.size())
      {
        return false;
      }

      for (size_t i = 0uz; i < a.size(); ++i)
      {
        if (krys::web::style::RequiresInterpolationForAccumulativeIteration(a[i], b[i], aStyle, bStyle))
        {
          return true;
        }
      }

      return false;
    }

    KRYS_NODISCARD css::CommaSeparatedList<StyleType, InlineCapacity>
      Blend(const css::CommaSeparatedList<StyleType, InlineCapacity> &a,
            const css::CommaSeparatedList<StyleType, InlineCapacity> &b, const auto &context) noexcept
    {
      auto size = a.size();
      typename css::CommaSeparatedList<StyleType, InlineCapacity>::Container result;

      result.reserve(size);
      for (size_t i = 0uz; i < size; ++i)
      {
        result.push_back(krys::web::style::Blend(a[i], b[i], context));
      }

      return {krys::move(result)};
    }

    KRYS_NODISCARD css::CommaSeparatedList<StyleType, InlineCapacity>
      Blend(const css::CommaSeparatedList<StyleType, InlineCapacity> &a,
            const css::CommaSeparatedList<StyleType, InlineCapacity> &b, const RenderStyle &aStyle,
            const RenderStyle &bStyle, const auto &context) noexcept
    {
      auto size = a.size();
      typename css::CommaSeparatedList<StyleType, InlineCapacity>::Container result {};

      result.reserve(size);
      for (size_t i = 0uz; i < size; ++i)
      {
        result.push_back(krys::web::style::Blend(a[i], b[i], aStyle, bStyle, context));
      }

      return {krys::move(result)};
    }
  };

#pragma endregion
}
