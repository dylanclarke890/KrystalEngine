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

#include "Krystal.Web/CSS/Align/Computed/AlignItems.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Align/Computed/Internals/AlignmentSerialisation.hpp"
#include "Krystal.Web/CSS/Align/Computed/Internals/AlignmentToComputed.hpp"
#include "Krystal.Web/CSS/Align/Specified/AlignItems.hpp"
#include "Krystal.Web/CSS/Align/Used/Internals/AlignmentFromComputed.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::traits
{
  computed::AlignItems
    ToComputed<computed::AlignItems>::operator()(const specified::AlignItems &value) noexcept
  {
    using computed::AlignItems;
    return krys::SwitchOn(
      value, [](keywords::Normal keyword) -> AlignItems { return keyword; },
      [](keywords::Stretch keyword) -> AlignItems { return keyword; },
      [](const specified::BaselinePosition &value) -> AlignItems
      { return {keywords::Baseline {}, computed::detail::ComputedBaselinePreference(value)}; },
      [](const specified::PositionalAlignment<specified::SelfPosition> &value) -> AlignItems
      { return computed::detail::ComputedPositioned<AlignItems>(value); });
  }

  void Serialise<computed::AlignItems>::operator()(StringBuilder &builder,
                                                   const computed::AlignItems &value) noexcept
  {
    using Kind = computed::AlignItems::Kind;
    switch (value.Alternative())
    {
      case Kind::Positioned:
        computed::detail::SerialisePositioned(builder, *value.Positioned(), value.Overflow());
        return;
      case Kind::Normal:   builder.Append(u8"normal"); return;
      case Kind::Stretch:  builder.Append(u8"stretch"); return;
      case Kind::Baseline: computed::detail::SerialiseBaseline(builder, *value.Baseline()); return;
    }
  }

  used::SelfAlignment ToUsed<computed::AlignItems, used::SelfAlignment>::operator()(
    const computed::AlignItems &value, used::SelfAlignment normal,
    const used::SelfAlignmentContext &context) noexcept
  {
    using Kind = computed::AlignItems::Kind;
    switch (value.Alternative())
    {
      case Kind::Positioned:
        return used::detail::ToSelfAlignment(*value.Positioned(), value.Overflow(), normal, context);
      case Kind::Normal:   return normal;
      case Kind::Stretch:  return {used::SelfPosition::Stretch};
      case Kind::Baseline: return used::detail::ToSelfAlignment(*value.Baseline());
    }
    krys_unreachable();
  }
}
