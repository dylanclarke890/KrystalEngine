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

#include "Krystal.Web/CSS/Text/Computed/TextIndent.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Text/Specified/TextIndent.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"

namespace krys::web::css::traits
{
  computed::TextIndent
    ToComputed<computed::TextIndent>::operator()(const specified::TextIndent &value,
                                                 const ComputationContext &context) noexcept
  {
    using computed::TextIndentLength;
    return krys::SwitchOn(
      value, [&](const specified::LengthPercentage<All> &length) -> computed::TextIndent
      { return TextIndentLength {css::ToComputed(length, context)}; },
      [&](const auto &indent) -> computed::TextIndent
      {
        return {TextIndentLength {css::ToComputed(GetPart<0>(indent), context)}, GetPart<1>(indent),
                GetPart<2>(indent)};
      });
  }

  bool Blend<computed::TextIndent>::CanBlend(const computed::TextIndent &a,
                                             const computed::TextIndent &b) noexcept
  {
    return a.Hanging == b.Hanging && a.EachLine == b.EachLine && css::CanBlend(a.Length, b.Length);
  }

  computed::TextIndent Blend<computed::TextIndent>::operator()(const computed::TextIndent &a,
                                                               const computed::TextIndent &b,
                                                               const BlendingContext &context) noexcept
  {
    krys_debug_assert(a.Hanging == b.Hanging);
    krys_debug_assert(a.EachLine == b.EachLine);
    return computed::TextIndent {css::Blend(a.Length, b.Length, context), a.Hanging, a.EachLine};
  }
}
