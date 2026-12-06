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

#include "Krystal.Web/Css/Modules/Transitions/Computed/SingleTransitionProperty.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Transitions/Specified/SingleTransitionProperty.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::SingleTransitionProperty
    CSSValueConversion<css::computed::SingleTransitionProperty>::operator()(BuilderState &state,
                                                                            const css::Value &value) noexcept
  {
    using Computed = css::computed::SingleTransitionProperty;
    const auto *typed =
      RequiredDowncast<css::TypedValue<css::specified::SingleTransitionProperty>>(state, value);
    if (!typed)
    {
      return css::keywords::All {};
    }
    return krys::SwitchOn(
      typed->Get().Value, [](const css::PropertyIdentifier &property) -> Computed { return property.Value; },
      [](const css::CustomIdentifier &name) -> Computed { return css::CustomIdentifier {name}; },
      [](auto keyword) -> Computed { return keyword; });
  }

  Ref<css::Value> CSSValueCreation<css::computed::SingleTransitionProperty>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::SingleTransitionProperty &value) noexcept
  {
    using Computed = css::computed::SingleTransitionProperty;
    using css::specified::SingleTransitionProperty;
    auto specified = value.SwitchOn(
      [](const Computed::UnknownProperty &property) -> SingleTransitionProperty { return {property.Value}; },
      [](const Computed::SingleProperty &property) -> SingleTransitionProperty
      { return {css::CustomIdentifier {AnimatablePropertyAsString(property.Value)}}; },
      [](auto keyword) -> SingleTransitionProperty { return {keyword}; });
    return css::TypedValue<SingleTransitionProperty>::Create(krys::move(specified));
  }
}
