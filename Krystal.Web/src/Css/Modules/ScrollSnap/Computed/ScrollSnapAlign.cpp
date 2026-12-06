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

#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapAlign.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Specified/ScrollSnapAlign.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  namespace
  {
    KRYS_NODISCARD css::computed::ScrollSnapAxisAlignType
      ScrollSnapAxisAlignOf(const css::specified::ScrollSnapAxisAlign &align) noexcept
    {
      using Type = css::computed::ScrollSnapAxisAlignType;
      return krys::SwitchOn(
        align, [](css::keywords::None) { return Type::None; },
        [](css::keywords::Start) { return Type::Start; }, [](css::keywords::End) { return Type::End; },
        [](css::keywords::Center) { return Type::Center; });
    }

    KRYS_NODISCARD css::specified::ScrollSnapAxisAlign
      SpecifiedScrollSnapAxisAlign(css::computed::ScrollSnapAxisAlignType align) noexcept
    {
      switch (align)
      {
        case css::computed::ScrollSnapAxisAlignType::None:   return css::keywords::None {};
        case css::computed::ScrollSnapAxisAlignType::Start:  return css::keywords::Start {};
        case css::computed::ScrollSnapAxisAlignType::Center: return css::keywords::Center {};
        case css::computed::ScrollSnapAxisAlignType::End:    return css::keywords::End {};
      }
      std::unreachable();
    }
  }

  css::computed::ScrollSnapAlign
    CSSValueConversion<css::computed::ScrollSnapAlign>::operator()(BuilderState &state,
                                                                   const css::Value &value) noexcept
  {
    const auto *align = RequiredDowncast<css::TypedValue<css::specified::ScrollSnapAlign>>(state, value);
    if (!align)
    {
      return css::keywords::None {};
    }
    return {ScrollSnapAxisAlignOf(align->Get().first()), ScrollSnapAxisAlignOf(align->Get().second())};
  }

  Ref<css::Value> CSSValueCreation<css::computed::ScrollSnapAlign>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::ScrollSnapAlign &value) noexcept
  {
    return css::TypedValue<css::specified::ScrollSnapAlign>::Create(css::specified::ScrollSnapAlign {
      SpecifiedScrollSnapAxisAlign(value.BlockAlign), SpecifiedScrollSnapAxisAlign(value.InlineAlign)});
  }
}
