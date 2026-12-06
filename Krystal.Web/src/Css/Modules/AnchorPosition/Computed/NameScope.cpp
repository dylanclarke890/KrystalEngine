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

#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/NameScope.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/NameScope.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  NameScope CSSValueConversion<NameScope>::operator()(BuilderState &state, const css::Value &value) noexcept
  {
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::NameScope>>(state, value);
    if (!typed)
    {
      return css::keywords::None {};
    }
    return krys::SwitchOn(
      typed->Get().Value, [](css::keywords::None) -> NameScope { return css::keywords::None {}; },
      [&](css::keywords::All) -> NameScope { return {css::keywords::All {}, state.StyleScopeOrdinal()}; },
      [&](const css::CommaSeparatedList<css::CustomIdentifier> &names) -> NameScope
      {
        css::CommaSeparatedListHashSet<css::CustomIdentifier> set;
        for (const auto &name : names)
        {
          set.Value.insert(name);
        }
        return {krys::move(set), state.StyleScopeOrdinal()};
      });
  }

  Ref<css::Value> CSSValueCreation<NameScope>::operator()(css::ValuePool &, const RenderStyle &,
                                                          const NameScope &value) noexcept
  {
    auto specified = value.SwitchOn(
      [](const css::CommaSeparatedListHashSet<css::CustomIdentifier> &set) -> css::specified::NameScope
      {
        css::CommaSeparatedList<css::CustomIdentifier> names;
        for (const auto &name : set)
        {
          names.Value.push_back(name);
        }
        return {krys::move(names)};
      },
      [](auto keyword) -> css::specified::NameScope { return {keyword}; });
    return css::TypedValue<css::specified::NameScope>::Create(krys::move(specified));
  }
}
