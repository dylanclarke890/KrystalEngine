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

#include "Krystal.Web/CSS/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"

namespace krys::web::css::traits
{
  computed::TextAlign ToComputed<computed::TextAlign>::operator()(const specified::TextAlign &value,
                                                                  const ComputationContext &context) noexcept
  {
    auto &parentStyle = context.ParentStyle();

    // User agents are expected to have a rule in their user agent stylesheet that matches 'th' elements that
    // have a parent node whose computed value for the 'text-align' property is its initial value, whose
    // declaration block consists of just a single declaration that sets the 'text-align' property to the
    // value 'center'.
    // @see https://html.spec.whatwg.org/multipage/rendering.html#rendering
    auto thCenter = [&]
    {
      if (parentStyle.TextAlign() == computed::TextAlign::Start)
      {
        return computed::TextAlign::Center;
      }
      return parentStyle.TextAlign();
    };

    auto matchParent = [&]
    {
      const auto *element = context.GetElement();

      if (element && element == context.GetDocument().DocumentElement().get())
      {
        return computed::TextAlign::Start;
      }
      if (parentStyle.TextAlign() == computed::TextAlign::Start)
      {
        return parentStyle.GetWritingMode().IsBidiLTR() ? computed::TextAlign::Left
                                                        : computed::TextAlign::Right;
      }
      if (parentStyle.TextAlign() == computed::TextAlign::End)
      {
        return parentStyle.GetWritingMode().IsBidiLTR() ? computed::TextAlign::Right
                                                        : computed::TextAlign::Left;
      }

      return parentStyle.TextAlign();
    };

    return krys::SwitchOn(
      value, [&](keywords::InternalThCenter) { return thCenter(); }, [&](keywords::MatchParent)
      { return matchParent(); }, [](auto keyword) { return FromKeyword<computed::TextAlign>(keyword); });
  }
}
