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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Internals/Concepts.hpp"
#include "Krystal.Web/Css/Values/Internals/NoConversionDataRequiredTag.hpp"
#include <ranges>
#include <tuple>
#include <utility>

/// @file
/// @brief Conversions between specified and computed values. Both are chosen by the type that's wanted.

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::style
{
  class BuilderState;
}

namespace krys::web::css
{
  class ToLengthConversionData;

  namespace traits
  {
    template <typename T>
    struct ToComputed;

    template <typename T>
    struct ToSpecified;
  }

  namespace detail
  {
    template <typename T>
    constexpr bool IsVariant = false;

    template <typename... Ts>
    constexpr inline bool IsVariant<Variant<Ts...>> = true;

    template <typename T>
    concept ConstructibleFromRange =
      RangeLike<T>
      && requires(std::ranges::empty_view<typename T::value_type> range) { T(std::from_range, range); };

    /// @brief @p value as a @p T, which @p TConversion converts to unless it's one already. Conversions that
    /// don't need the context don't take it.
    template <template <typename> typename TConversion, typename T, typename TValue, typename... TContext>
    KRYS_NODISCARD T Convert(const TValue &value, TContext &...context) noexcept
    {
      if constexpr (SameType<T, TValue>)
      {
        return value;
      }
      else if constexpr (requires { TConversion<T> {}(value, context...); })
      {
        return TConversion<T> {}(value, context...);
      }
      else
      {
        return TConversion<T> {}(value);
      }
    }

    /// @brief The @p T whose members are converted from those of @p value, which has the same structure.
    template <template <typename> typename TConversion, typename T, typename TValue, typename... TContext>
    KRYS_NODISCARD T ConvertMembers(const TValue &value, TContext &...context) noexcept
    {
      if constexpr (OptionalLike<T>)
      {
        using Value = remove_cvref_t<decltype(*std::declval<const T &>())>;
        if (value)
        {
          return Convert<TConversion, Value>(*value, context...);
        }
        return null;
      }
      else if constexpr (IsVariant<T>)
      {
        // Alternatives convert to the ones in the same place.
        static_assert(IsVariant<TValue> && std::variant_size_v<T> == std::variant_size_v<TValue>);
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
      else if constexpr (ConstructibleFromRange<T>)
      {
        return T(std::from_range,
                 value
                   | std::views::transform(
                     [&](const auto &element)
                     { return Convert<TConversion, typename T::value_type>(element, context...); }));
      }
      else
      {
        static_assert(TupleLike<T>, "This type needs its own conversion");
        constexpr auto HasSameSize = []
        {
          if constexpr (TupleLike<TValue>)
          {
            return std::tuple_size_v<TValue> == std::tuple_size_v<T>;
          }
          else
          {
            return false;
          }
        }();

        if constexpr (HasSameSize)
        {
          return [&]<size_t... I>(std::index_sequence<I...>)
          {
            using std::get;
            return T {
              Convert<TConversion, remove_cvref_t<std::tuple_element_t<I, T>>>(get<I>(value), context...)...};
          }(std::make_index_sequence<std::tuple_size_v<T>> {});
        }
        else
        {
          static_assert(std::tuple_size_v<T> == 1,
                        "Only wrappers convert from a value without their members");
          return T {Convert<TConversion, remove_cvref_t<std::tuple_element_t<0, T>>>(value, context...)};
        }
      }
    }
  }

  /// @brief Converts a specified value to the computed type @p T. By default, member by member from a value
  /// with the same structure; other types specialise it:
  ///
  /// template <>
  /// struct traits::ToComputed<computed::X>
  /// {
  ///   computed::X operator()(const specified::X &, const style::BuilderState &) noexcept;
  /// };
  ///
  /// The state is left out if it isn't needed.
  template <typename T>
  struct traits::ToComputed
  {
    template <typename TValue, typename... TContext>
    KRYS_NODISCARD T operator()(const TValue &value, TContext &...context) noexcept
    {
      return css::detail::ConvertMembers<css::traits::ToComputed, T>(value, context...);
    }
  };

  /// @brief Converts a computed value back to the specified type @p T, as `ToComputed` does the other way,
  /// with the `RenderStyle` the value is from.
  template <typename T>
  struct traits::ToSpecified
  {
    template <typename TValue, typename... TContext>
    KRYS_NODISCARD T operator()(const TValue &value, TContext &...context) noexcept
    {
      return css::detail::ConvertMembers<css::traits::ToSpecified, T>(value, context...);
    }
  };

  /// @brief The @p T that the specified @p value computes to.
  /// @param context The `BuilderState`; where there isn't one, a `ToLengthConversionData`, or a
  /// `NoConversionDataRequiredTag` for values that don't depend on anything.
  // The context is for every member, so it's never forwarded.
  // NOLINTBEGIN(cppcoreguidelines-missing-std-forward)
  template <typename T, typename TValue, typename... TContext>
  KRYS_NODISCARD T ToComputed(const TValue &value, TContext &&...context) noexcept
  {
    return css::detail::Convert<css::traits::ToComputed, T>(value, context...);
  }

  /// @brief The specified @p T for the computed @p value.
  template <typename T, typename TValue, typename... TContext>
  KRYS_NODISCARD T ToSpecified(const TValue &value, TContext &&...context) noexcept
  {
    return css::detail::Convert<css::traits::ToSpecified, T>(value, context...);
  }

  // NOLINTEND(cppcoreguidelines-missing-std-forward)
}
