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

#include "Krystal.Web/Css/Align/Computed/AlignContent.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/AlignmentConversion.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignContent.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  used::ContentAlignment AlignContent::Resolve(Maybe<used::ContentAlignment> valueForNormal) const noexcept
  {
    switch (Alternative())
    {
      case Kind::Positioned:   return detail::UsedContentAlignment(*Positioned(), Overflow());
      case Kind::Normal:       return valueForNormal.value_or(used::ContentPosition::Normal);
      case Kind::Baseline:     return detail::UsedContentAlignment(*Baseline());
      case Kind::Distribution: return detail::UsedContentAlignment(*Distribution());
    }
    krys_unreachable();
  }
}

namespace krys::web::css::traits
{
  computed::AlignContent
    ToComputed<computed::AlignContent>::operator()(const specified::AlignContent &value) noexcept
  {
    using computed::AlignContent;
    return krys::SwitchOn(
      value, [](keywords::Normal keyword) -> AlignContent { return keyword; },
      [](const specified::BaselinePosition &value) -> AlignContent
      { return {keywords::Baseline {}, computed::detail::ComputedBaselinePreference(value)}; },
      [](const specified::ContentDistribution &value) -> AlignContent
      { return css::ToComputed<computed::ContentDistribution>(value); },
      [](const specified::PositionalAlignment<specified::ContentPosition> &value) -> AlignContent
      { return computed::detail::ComputedPositioned<AlignContent>(value); });
  }

  void Serialise<computed::AlignContent>::operator()(StringBuilder &builder,
                                                     const computed::AlignContent &value) noexcept
  {
    using Kind = computed::AlignContent::Kind;
    switch (value.Alternative())
    {
      case Kind::Positioned:
        computed::detail::SerialisePositioned(builder, *value.Positioned(), value.Overflow());
        return;
      case Kind::Normal:       builder.Append(u8"normal"); return;
      case Kind::Baseline:     computed::detail::SerialiseBaseline(builder, *value.Baseline()); return;
      case Kind::Distribution: css::Serialise(builder, *value.Distribution()); return;
    }
  }
}
