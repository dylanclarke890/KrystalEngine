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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/ToSpecified.hpp"
#include "Krystal.Web/Css/Values/Traits/TraverseSubresourcesIn.hpp"
#include <type_traits>
#include <utility>
#include <variant>

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  /// @brief Whether a type is handled as the one of its alternatives that it holds. Types that
  /// set it need `krys::SwitchOn`.
  template <typename>
  constexpr bool TreatAsVariantLike = false;

  template <typename T>
  concept VariantLike = TreatAsVariantLike<T> || ShapeOf<T> == ShapeKind::Variant;

  template <typename... Ts>
  constexpr inline bool TreatAsVariantLike<Variant<Ts...>> = true;

  namespace detail
  {
    /// @brief The first of @p Ts that the tokens start with, as the variant @p TResult.
    template <typename TResult, typename... Ts>
    struct ParseFirstOf
    {
      KRYS_NODISCARD Maybe<TResult> operator()(TokenRange &tokens, PropertyParserState &state,
                                               const NumberParsingOptions &options) noexcept
      {
        Maybe<TResult> result;
        auto tryParse = [&]<typename T>(std::type_identity<T>)
        {
          if (auto value = Parse<T>(tokens, state, options))
          {
            result = TResult {krys::move(*value)};
          }
          return result.has_value();
        };
        (void)(tryParse(std::type_identity<Ts> {}) || ...);
        return result;
      }
    };
  }

  namespace detail
  {
    template <typename T, typename TVariant>
    struct ParseDerivedVariant;

    template <typename T, typename... Ts>
    struct ParseDerivedVariant<T, Variant<Ts...>> : ParseFirstOf<T, Ts...>
    {
    };
  }

  namespace traits
  {
    template <typename... Ts>
    struct Parse<Variant<Ts...>> : detail::ParseFirstOf<Variant<Ts...>, Ts...>
    {
    };

    /// @brief A class derived from a `Variant`, such as a `OneOf`, is variant-like through it.
    template <DerivedFromVariant T>
    struct Shape<T> : VariantShape
    {
    };

    /// @brief The first alternative of the `Variant` @p T derives from that the tokens start with.
    template <DerivedFromVariant T>
    struct Parse<T> : detail::ParseDerivedVariant<T, VariantBase<T>>
    {
    };
  }

  template <typename T, typename... TContext>
  void SerialiseOnVariantLike(StringBuilder &builder, const T &value, TContext &&...context) noexcept
  {
    krys::SwitchOn(value, [&](const auto &alternative)
                   { Serialise(builder, alternative, std::forward<TContext>(context)...); });
  }

  namespace traits
  {
    template <VariantLike T>
    struct Serialise<T>
    {
      template <typename... TContext>
      void operator()(StringBuilder &builder, const T &value, TContext &&...context) noexcept
      {
        SerialiseOnVariantLike(builder, value, std::forward<TContext>(context)...);
      }
    };

    template <VariantLike T>
    struct CollectDependencies<T>
    {
      void operator()(ComputedStyleDependencies &dependencies, const T &value) noexcept
      {
        krys::SwitchOn(value,
                       [&](const auto &alternative) { css::CollectDependencies(dependencies, alternative); });
      }
    };

    template <VariantLike T>
    struct MayDependOnBaseUrlIn<T>
    {
      KRYS_NODISCARD bool operator()(const T &value) const noexcept
      {
        return krys::SwitchOn(value,
                              [](const auto &alternative) { return css::MayDependOnBaseUrlIn(alternative); });
      }
    };

    template <VariantLike T>
    struct TraverseSubresourcesIn<T>
    {
      KRYS_NODISCARD bool operator()(const Func<bool(const CachedResource &)> &handler,
                                     const T &value) const noexcept
      {
        return krys::SwitchOn(value, [&](const auto &alternative)
                              { return css::TraverseSubresourcesIn(handler, alternative); });
      }
    };
  }

  namespace detail
  {
    /// @brief Converts each alternative to the one in the same place.
    template <template <typename> typename TConversion, typename T>
    struct VariantConversion
    {
      template <typename TValue, typename... TContext>
      KRYS_NODISCARD T operator()(const TValue &value, TContext &...context) noexcept
      {
        static_assert(std::variant_size_v<T> == std::variant_size_v<TValue>);
        return [&]<size_t... I>(std::index_sequence<I...>)
        {
          Maybe<T> result;
          (void)((value.index() == I
                  && (result.emplace(std::in_place_index<I>,
                                     Convert<TConversion, std::variant_alternative_t<I, T>>(
                                       *std::get_if<I>(&value), context...)),
                      true))
                 || ...);
          return krys::move(*result);
        }(std::make_index_sequence<std::variant_size_v<T>> {});
      }
    };
  }

  namespace traits
  {
    template <typename... Ts>
    struct ToComputed<Variant<Ts...>> : detail::VariantConversion<ToComputed, Variant<Ts...>>
    {
    };

    template <typename... Ts>
    struct ToSpecified<Variant<Ts...>> : detail::VariantConversion<ToSpecified, Variant<Ts...>>
    {
    };

    /// @brief Only values with the same alternative blend.
    template <typename... Ts>
    struct Blend<Variant<Ts...>>
    {
      template <typename... TContext>
      KRYS_NODISCARD static bool Equals(const Variant<Ts...> &from, const Variant<Ts...> &to,
                                        const TContext &...context) noexcept
      {
        return std::visit(krys::CreateVisitor([&]<typename U>(const U &a, const U &b) -> bool
                                              { return EqualsForBlending(a, b, context...); },
                                              [](const auto &, const auto &) -> bool { return false; }),
                          from, to);
      }

      template <typename... TContext>
      KRYS_NODISCARD static bool CanBlend(const Variant<Ts...> &from, const Variant<Ts...> &to,
                                          const TContext &...context) noexcept
      {
        return std::visit(krys::CreateVisitor([&]<typename U>(const U &a, const U &b) -> bool
                                              { return css::CanBlend(a, b, context...); },
                                              [](const auto &, const auto &) -> bool { return false; }),
                          from, to);
      }

      template <typename... TContext>
      KRYS_NODISCARD static bool
        RequiresInterpolationForAccumulativeIteration(const Variant<Ts...> &from, const Variant<Ts...> &to,
                                                      const TContext &...context) noexcept
      {
        return std::visit(krys::CreateVisitor(
                            [&]<typename U>(const U &a, const U &b) -> bool
                            { return css::RequiresInterpolationForAccumulativeIteration(a, b, context...); },
                            [](const auto &, const auto &) -> bool { return false; }),
                          from, to);
      }

      template <typename TContext>
      KRYS_NODISCARD Variant<Ts...> operator()(const Variant<Ts...> &from, const Variant<Ts...> &to,
                                               const TContext &context) noexcept
      {
        using T = Variant<Ts...>;
        return std::visit(krys::CreateVisitor([&]<typename U>(const U &a, const U &b) -> T
                                              { return css::Blend(a, b, context); },
                                              [](const auto &, const auto &) -> T { krys_unreachable(); }),
                          from, to);
      }
    };
  }
}

/// @brief Defines variant-like conformance for a type.
#define KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(T)                                                              \
  template <>                                                                                                \
  constexpr inline bool ::krys::web::css::TreatAsVariantLike<T> = true;
