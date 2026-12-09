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
#include "Krystal.Web/Css/Values/Traits/NoConversionDataRequiredTag.hpp"

/// @file
/// @brief Conversions between specified and computed values. Both are chosen by the type that's wanted.

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css
{
  class ToLengthConversionData;

  namespace traits
  {
    /// @brief Converts a specified value to the computed type @p T. Types with parts convert part by part,
    /// from a value with the same structure. Other types specialise it:
    ///
    /// template <>
    /// struct ToComputed<computed::X>
    /// {
    ///   computed::X operator()(const specified::X &, const css::StyleBuilderState &) noexcept;
    /// };
    ///
    /// The state is left out if it isn't needed.
    template <typename T>
    struct ToComputed;

    /// @brief Converts a computed value back to the specified type @p T, as `ToComputed` does the other way,
    /// with the `RenderStyle` the value is from.
    template <typename T>
    struct ToSpecified;
  }

  namespace detail
  {
    /// @brief @p value as a @p T, which @p TConversion converts to unless it's one already. Conversions that
    /// don't need the context don't take it.
    template <template <typename> typename TConversion, typename T, typename TValue, typename... TContext>
    KRYS_NODISCARD T Convert(const TValue &value, TContext &...context) noexcept
    {
      if constexpr (SameType<T, TValue>)
      {
        return value;
      }
      else
      {
        static_assert(sizeof(TConversion<T>), "The header with its conversion is missing");
        if constexpr (requires { TConversion<T> {}(value, context...); })
        {
          return TConversion<T> {}(value, context...);
        }
        else
        {
          return TConversion<T> {}(value);
        }
      }
    }
  }

  /// @brief The @p T that the specified @p value computes to.
  /// @param context The `StyleBuilderState`; where there isn't one, a `ToLengthConversionData`, or a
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
