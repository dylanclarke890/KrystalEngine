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

#include "Krystal.Web/Css/Modules/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  namespace detail_length_wrapper
  {
    // Without keywords, the specified numeric itself.
    template <typename N>
    typename N::CSS SpecifiedOf(const LengthWrapperBase<N> *);

    template <typename N, css::specified::PrimitiveKeyword K, css::specified::PrimitiveKeyword... Ks>
    css::specified::PrimitiveNumericOrKeyword<typename N::CSS, K, Ks...>
      SpecifiedOf(const LengthWrapperBase<N, K, Ks...> *);
  }

  /// @brief The typed specified value a length wrapper's property parses into.
  template <LengthWrapperBaseDerived T>
  using LengthWrapperSpecified = decltype(detail_length_wrapper::SpecifiedOf(std::declval<const T *>()));
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <css::computed::LengthWrapperBaseDerived T>
  struct CSSValueConversion<T>
  {
    KRYS_NODISCARD T operator()(BuilderState &state, const css::Value &value) noexcept
    {
      using namespace css::literals;
      using Specified = css::computed::LengthWrapperSpecified<T>;
      using SpecifiedNumeric = typename T::Specified::CSS;
      const auto *typed = RequiredDowncast<css::TypedValue<Specified>>(state, value);
      if (!typed)
      {
        return 0_css_px;
      }
      return krys::SwitchOn(
        typed->Get(), [&](const typename Specified::Raw &raw) -> T
        { return T {ConvertToStyle(SpecifiedNumeric {raw}, state)}; },
        [&](const typename Specified::Calc &calc) -> T
        { return T {ConvertToStyle(SpecifiedNumeric {calc}, state)}; },
        [](css::specified::PrimitiveKeyword auto keyword) -> T { return T {keyword}; });
    }
  };
}
