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

#include "Krystal.Web/Css/Align/Computed/JustifySelf.hpp"
#include "Krystal.Web/Css/Align/Computed/JustifyItems.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/AlignmentSerialisation.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/AlignmentToComputed.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifySelf.hpp"
#include "Krystal.Web/Css/Align/Used/Internals/AlignmentFromComputed.hpp"
#include "Krystal.Web/Css/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  bool JustifySelf::ResolvesToStretch(const JustifyItems &parentItems, bool normalIsStretch) const noexcept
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
  computed::JustifySelf
    ToComputed<computed::JustifySelf>::operator()(const specified::JustifySelf &value) noexcept
  {
    using computed::JustifySelf;
    return krys::SwitchOn(
      value, [](keywords::Auto keyword) -> JustifySelf { return keyword; },
      [](const specified::JustifySelfPosition &value) -> JustifySelf
      { return computed::detail::ComputedPositioned<JustifySelf>(value); },
      [](keywords::Stretch keyword) -> JustifySelf { return keyword; },
      [](const specified::BaselinePosition &value) -> JustifySelf
      { return {keywords::Baseline {}, computed::detail::ComputedBaselinePreference(value)}; },
      [](keywords::AnchorCenter keyword) -> JustifySelf { return keyword; });
  }

  void Serialise<computed::JustifySelf>::operator()(StringBuilder &builder,
                                                    const computed::JustifySelf &value) noexcept
  {
    using Kind = computed::JustifySelf::Kind;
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

  used::SelfAlignment ToUsed<computed::JustifySelf, used::SelfAlignment>::operator()(
    const computed::JustifySelf &value, used::SelfAlignment normal,
    const used::SelfAlignmentContext &context) noexcept
  {
    using Kind = computed::JustifySelf::Kind;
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

  used::SelfAlignment ToUsed<computed::JustifySelf, used::SelfAlignment>::operator()(
    const computed::JustifySelf &value, const computed::JustifyItems &parentItems, used::SelfAlignment normal,
    const used::SelfAlignmentContext &context) noexcept
  {
    if (value.IsAuto())
    {
      return css::ToUsed<used::SelfAlignment>(parentItems, normal, context);
    }
    return (*this)(value, normal, context);
  }
}
