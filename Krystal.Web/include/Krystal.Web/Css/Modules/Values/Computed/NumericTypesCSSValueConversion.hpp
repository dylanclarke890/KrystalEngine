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

#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumbers.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Integer<R, V>>
  {
    KRYS_NODISCARD css::computed::Integer<R, V> operator()(BuilderState &builderState,
                                                           const css::Value &value) noexcept
    {
      const auto *typed =
        RequiredDowncast<css::TypedValue<css::specified::Integer<R, V>>>(builderState, value);
      if (!typed)
      {
        return 0_css_integer;
      }
      return ConvertToStyle(typed->Get(), builderState);
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Number<R, V>>
  {
    KRYS_NODISCARD css::computed::Number<R, V> operator()(BuilderState &builderState,
                                                          const css::Value &value) noexcept
    {
      // A property whose computed number is clamped takes any number.
      constexpr bool isClamped = R.ClampOptions == css::RangeClampOptions::ClampBoth;
      using Specified = conditional_t<isClamped, css::specified::Number<>, css::specified::Number<R, V>>;
      const auto *typed = RequiredDowncast<css::TypedValue<Specified>>(builderState, value);
      if (!typed)
      {
        return 0_css_number;
      }
      return {css::ClampToRange<R, V>(ConvertToStyle(typed->Get(), builderState).Value)};
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Length<R, V>>
  {
    KRYS_NODISCARD css::computed::Length<R, V> operator()(BuilderState &builderState,
                                                          const css::Value &value) noexcept
    {
      const auto *typed =
        RequiredDowncast<css::TypedValue<css::specified::Length<R, V>>>(builderState, value);
      if (!typed)
      {
        return 0_css_px;
      }
      return ConvertToStyle(typed->Get(), builderState);
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Time<R, V>>
  {
    KRYS_NODISCARD css::computed::Time<R, V> operator()(BuilderState &builderState,
                                                        const css::Value &value) noexcept
    {
      const auto *typed = RequiredDowncast<css::TypedValue<css::specified::Time<R, V>>>(builderState, value);
      if (!typed)
      {
        return 0_css_s;
      }
      return ConvertToStyle(typed->Get(), builderState);
    }
  };
}
