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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Inline/Computed/WebKitInitialLetter.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/InitialLetter.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::WebkitInitialLetter
    CSSValueConversion<css::computed::WebkitInitialLetter>::operator()(BuilderState &state,
                                                                       const css::Value &value) noexcept
  {
    const auto *letter = RequiredDowncast<css::TypedValue<css::specified::InitialLetter>>(state, value);
    if (!letter)
    {
      return css::keywords::Normal {};
    }
    return krys::SwitchOn(
      letter->Get().Value, [](css::keywords::Normal) -> css::computed::WebkitInitialLetter
      { return css::keywords::Normal {}; }, [&](const auto &sizeAndSink) -> css::computed::WebkitInitialLetter
      { return {ConvertToStyle(sizeAndSink.first(), state), ConvertToStyle(sizeAndSink.second(), state)}; });
  }

  Ref<css::Value> CSSValueCreation<css::computed::WebkitInitialLetter>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::WebkitInitialLetter &value) noexcept
  {
    using css::specified::InitialLetter;
    if (value.IsNormal())
    {
      return css::TypedValue<InitialLetter>::Create(InitialLetter {css::keywords::Normal {}});
    }
    using Number = css::computed::Number<css::NonNegative, float>;
    return css::TypedValue<InitialLetter>::Create(InitialLetter {css::MinimallySerialisingSpaceSeparatedPair {
      ConvertToCSS(Number {value.Height()}, style), ConvertToCSS(Number {value.Drop()}, style)}});
  }
}
