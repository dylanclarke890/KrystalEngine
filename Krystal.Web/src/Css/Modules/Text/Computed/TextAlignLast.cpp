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

#include "Krystal.Web/Css/Modules/Text/Computed/TextAlignLast.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"

namespace krys::web::style
{
  css::computed::TextAlignLast
    CSSValueConversion<css::computed::TextAlignLast>::operator()(BuilderState &state,
                                                                 const css::Value &value) noexcept
  {
    auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return css::computed::TextAlignLast::Auto;
    }

    if (!primitiveValue->IsValueId())
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::computed::TextAlignLast::Auto;
    }

    if (primitiveValue->ValueId() == css::ValueId::MatchParent)
    {
      auto &parentStyle = state.ParentStyle();

      if (parentStyle.TextAlignLast() == css::computed::TextAlignLast::Start)
      {
        return parentStyle.GetWritingMode().IsBidiLTR() ? css::computed::TextAlignLast::Left
                                                        : css::computed::TextAlignLast::Right;
      }
      if (parentStyle.TextAlignLast() == css::computed::TextAlignLast::End)
      {
        return parentStyle.GetWritingMode().IsBidiLTR() ? css::computed::TextAlignLast::Right
                                                        : css::computed::TextAlignLast::Left;
      }
      return parentStyle.TextAlignLast();
    }

    return FromCSSValue<css::computed::TextAlignLast>(value);
  }
}
