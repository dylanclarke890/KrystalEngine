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

#include "Krystal.Web/CSS/Align/Computed/JustifyContent.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Align/Computed/Internals/AlignmentSerialisation.hpp"
#include "Krystal.Web/CSS/Align/Computed/Internals/AlignmentToComputed.hpp"
#include "Krystal.Web/CSS/Align/Specified/JustifyContent.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/Internals/AlignmentFromComputed.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::traits
{
  computed::JustifyContent
    ToComputed<computed::JustifyContent>::operator()(const specified::JustifyContent &value) noexcept
  {
    using computed::JustifyContent;
    return krys::SwitchOn(
      value, [](keywords::Normal keyword) -> JustifyContent { return keyword; },
      [](const specified::ContentDistribution &value) -> JustifyContent
      { return css::ToComputed<computed::ContentDistribution>(value); },
      [](const specified::PositionalAlignment<
         specified::OneOf<specified::ContentPosition, keywords::Left, keywords::Right>> &value)
        -> JustifyContent { return computed::detail::ComputedPositioned<JustifyContent>(value); });
  }

  void Serialise<computed::JustifyContent>::operator()(StringBuilder &builder,
                                                       const computed::JustifyContent &value) noexcept
  {
    using Kind = computed::JustifyContent::Kind;
    switch (value.Alternative())
    {
      case Kind::Positioned:
        computed::detail::SerialisePositioned(builder, *value.Positioned(), value.Overflow());
        return;
      case Kind::Normal:       builder.Append(u8"normal"); return;
      case Kind::Distribution: css::Serialise(builder, *value.Distribution()); return;
    }
  }

  used::ContentAlignment ToUsed<computed::JustifyContent, used::ContentAlignment>::operator()(
    const computed::JustifyContent &value, used::ContentAlignment normal,
    const used::ContentAlignmentContext &context) noexcept
  {
    using Kind = computed::JustifyContent::Kind;
    switch (value.Alternative())
    {
      case Kind::Positioned:
        return used::detail::ToContentAlignment(*value.Positioned(), value.Overflow(), context);
      case Kind::Normal:       return normal;
      case Kind::Distribution: return used::detail::ToContentAlignment(*value.Distribution());
    }
    krys_unreachable();
  }
}
