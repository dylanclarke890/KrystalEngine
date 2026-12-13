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

#include "Krystal.Web/Css/Align/Computed/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Computed/AlignItems.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/AlignmentSerialisation.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/AlignmentToComputed.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Used/Internals/AlignmentFromComputed.hpp"
#include "Krystal.Web/Css/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  bool AlignSelf::ResolvesToStretch(const AlignItems &parentItems, bool normalIsStretch) const noexcept
  {
    if (IsAuto())
    {
      return parentItems.ResolvesToStretch(normalIsStretch);
    }
    return IsStretch() || (Positioned() == Position::Normal && normalIsStretch);
  }
}

namespace krys::web::css::traits
{
  computed::AlignSelf ToComputed<computed::AlignSelf>::operator()(const specified::AlignSelf &value) noexcept
  {
    using computed::AlignSelf;
    return krys::SwitchOn(
      value, [](keywords::Auto keyword) -> AlignSelf { return keyword; },
      [](const specified::AlignSelfPosition &value) -> AlignSelf
      { return computed::detail::ComputedPositioned<AlignSelf>(value); },
      [](keywords::Stretch keyword) -> AlignSelf { return keyword; },
      [](const specified::BaselinePosition &value) -> AlignSelf
      { return {keywords::Baseline {}, computed::detail::ComputedBaselinePreference(value)}; },
      [](keywords::AnchorCenter keyword) -> AlignSelf { return keyword; });
  }

  void Serialise<computed::AlignSelf>::operator()(StringBuilder &builder,
                                                  const computed::AlignSelf &value) noexcept
  {
    using Kind = computed::AlignSelf::Kind;
    switch (value.Alternative())
    {
      case Kind::Positioned:
        computed::detail::SerialisePositioned(builder, *value.Positioned(), value.Overflow());
        return;
      case Kind::Auto:         builder.Append(u8"auto"); return;
      case Kind::Stretch:      builder.Append(u8"stretch"); return;
      case Kind::Baseline:     computed::detail::SerialiseBaseline(builder, *value.Baseline()); return;
      case Kind::AnchorCenter: builder.Append(u8"anchor-center"); return;
    }
  }

  used::SelfAlignment ToUsed<computed::AlignSelf, used::SelfAlignment>::operator()(
    const computed::AlignSelf &value, used::SelfAlignment normal,
    const used::SelfAlignmentContext &context) noexcept
  {
    using Kind = computed::AlignSelf::Kind;
    switch (value.Alternative())
    {
      case Kind::Positioned:
        return used::detail::ToSelfAlignment(*value.Positioned(), value.Overflow(), normal, context);
      case Kind::Auto:         return normal;
      case Kind::Stretch:      return {used::SelfPosition::Stretch};
      case Kind::Baseline:     return used::detail::ToSelfAlignment(*value.Baseline());
      case Kind::AnchorCenter: return {used::SelfPosition::AnchorCenter};
    }
    krys_unreachable();
  }

  used::SelfAlignment ToUsed<computed::AlignSelf, used::SelfAlignment>::operator()(
    const computed::AlignSelf &value, const computed::AlignItems &parentItems, used::SelfAlignment normal,
    const used::SelfAlignmentContext &context) noexcept
  {
    if (value.IsAuto())
    {
      return css::ToUsed<used::SelfAlignment>(parentItems, normal, context);
    }
    return (*this)(value, normal, context);
  }
}
