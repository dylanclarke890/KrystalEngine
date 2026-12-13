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

#include "Krystal.Web/Css/Align/Computed/JustifyItems.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/AlignmentSerialisation.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/AlignmentToComputed.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifyItems.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/LegacyPosition.hpp"
#include "Krystal.Web/Css/Align/Used/Internals/AlignmentFromComputed.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::traits
{
  computed::JustifyItems
    ToComputed<computed::JustifyItems>::operator()(const specified::JustifyItems &value) noexcept
  {
    using computed::JustifyItems;
    return krys::SwitchOn(
      value, [](keywords::Normal keyword) -> JustifyItems { return keyword; },
      [](keywords::Stretch keyword) -> JustifyItems { return keyword; },
      [](const specified::BaselinePosition &value) -> JustifyItems
      { return {keywords::Baseline {}, computed::detail::ComputedBaselinePreference(value)}; },
      [](const specified::LegacyAlignment &value) -> JustifyItems
      {
        return {keywords::Legacy {},
                css::ToComputed<computed::LegacyPosition>(value.Get<specified::LegacyPosition>())};
      },
      [](keywords::Legacy keyword) -> JustifyItems { return keyword; },
      [](const specified::PositionalAlignment<
         specified::OneOf<specified::SelfPosition, keywords::Left, keywords::Right>> &value) -> JustifyItems
      { return computed::detail::ComputedPositioned<JustifyItems>(value); });
  }

  void Serialise<computed::JustifyItems>::operator()(StringBuilder &builder,
                                                     const computed::JustifyItems &value) noexcept
  {
    using Kind = computed::JustifyItems::Kind;
    switch (value.Alternative())
    {
      case Kind::Positioned:
        computed::detail::SerialisePositioned(builder, *value.Positioned(), value.Overflow());
        return;
      case Kind::Normal:   builder.Append(u8"normal"); return;
      case Kind::Stretch:  builder.Append(u8"stretch"); return;
      case Kind::Baseline: computed::detail::SerialiseBaseline(builder, *value.Baseline()); return;
      case Kind::Legacy:
        // `legacy` on its own behaves as `normal` unless the parent's is `legacy` with a position.
        // https://drafts.csswg.org/css-align/#valdef-justify-items-legacy
        if (auto position = value.Legacy())
        {
          builder.Append(u8"legacy ");
          css::Serialise(builder, *position);
          return;
        }
        builder.Append(u8"normal");
        return;
    }
  }

  used::SelfAlignment ToUsed<computed::JustifyItems, used::SelfAlignment>::operator()(
    const computed::JustifyItems &value, used::SelfAlignment normal,
    const used::SelfAlignmentContext &context) noexcept
  {
    using Kind = computed::JustifyItems::Kind;
    switch (value.Alternative())
    {
      case Kind::Positioned:
        return used::detail::ToSelfAlignment(*value.Positioned(), value.Overflow(), normal, context);
      case Kind::Normal:   return normal;
      case Kind::Stretch:  return {used::ItemPosition::Stretch};
      case Kind::Baseline: return used::detail::ToSelfAlignment(*value.Baseline());
      case Kind::Legacy:
        if (auto position = value.Legacy())
        {
          return {used::PositionInContext(ToKeywordId(*position), context), used::OverflowAlignment::Default,
                  used::ItemPositionType::Legacy};
        }
        return normal;
    }
    krys_unreachable();
  }
}
