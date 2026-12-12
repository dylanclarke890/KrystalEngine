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
#include "Krystal.Web/Css/AnchorPosition/AnchorPositionEvaluator.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignSelf.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::computed
{
  namespace
  {
    KRYS_NODISCARD used::OverflowAlignment UsedOverflowOfAlignSelf(Maybe<OverflowPosition> overflow) noexcept
    {
      if (!overflow)
      {
        return used::OverflowAlignment::Default;
      }
      return *overflow == OverflowPosition::Safe ? used::OverflowAlignment::Safe
                                                 : used::OverflowAlignment::Unsafe;
    }

    KRYS_NODISCARD used::ItemPosition UsedPositionOfAlignSelf(AlignSelf::Position position) noexcept
    {
      using Position = AlignSelf::Position;
      switch (position)
      {
        case Position::Normal:    return used::ItemPosition::Normal;
        case Position::Center:    return used::ItemPosition::Center;
        case Position::Start:     return used::ItemPosition::Start;
        case Position::End:       return used::ItemPosition::End;
        case Position::SelfStart: return used::ItemPosition::SelfStart;
        case Position::SelfEnd:   return used::ItemPosition::SelfEnd;
        case Position::FlowStart: return used::ItemPosition::FlowStart;
        case Position::FlowEnd:   return used::ItemPosition::FlowEnd;
      }
      krys_unreachable();
    }
  }

  used::SelfAlignment AlignSelf::Resolve(Maybe<used::SelfAlignment> valueForDefault) const noexcept
  {
    switch (Alternative())
    {
      case Kind::Auto: return valueForDefault.value_or(used::ItemPosition::Auto);
      case Kind::Positioned:
      {
        auto position = *Positioned();
        auto overflow = UsedOverflowOfAlignSelf(Overflow());
        if (position != Position::Normal)
        {
          return {UsedPositionOfAlignSelf(position), overflow};
        }
        // `safe normal` and `unsafe normal` keep what `normal` resolves to, with their overflow alignment.
        auto alignment = valueForDefault.value_or(used::ItemPosition::Normal);
        if (Overflow())
        {
          alignment.SetOverflow(overflow);
        }
        return alignment;
      }
      case Kind::Stretch: return {used::ItemPosition::Stretch};
      case Kind::Baseline:
        return {IsFirstBaseline() ? used::ItemPosition::Baseline : used::ItemPosition::LastBaseline};
      case Kind::AnchorCenter: return {used::ItemPosition::AnchorCenter};
    }
    krys_unreachable();
  }
}

namespace krys::web::css::traits
{
  computed::AlignSelf ToComputed<computed::AlignSelf>::operator()(const specified::AlignSelf &value) noexcept
  {
    using computed::AlignSelf;
    return krys::SwitchOn(
      value, [](keywords::Auto keyword) -> AlignSelf { return keyword; },
      [](const specified::AlignSelfPosition &position) -> AlignSelf
      {
        auto overflow = position.Overflow()
                          ? Maybe<computed::OverflowPosition> {css::ToComputed<computed::OverflowPosition>(
                              *position.Overflow())}
                          : null;
        return {css::ToComputed<AlignSelf::Position>(position.Position()), overflow};
      },
      [](keywords::Stretch stretch) -> AlignSelf { return stretch; },
      [](const specified::BaselinePosition &baseline) -> AlignSelf
      {
        auto preference = baseline.Preference()
                            ? css::ToComputed<computed::BaselinePreference>(*baseline.Preference())
                            : computed::BaselinePreference::First;
        return {keywords::Baseline {}, preference};
      },
      [](keywords::AnchorCenter anchorCenter) -> AlignSelf { return anchorCenter; });
  }

  void Serialise<computed::AlignSelf>::operator()(StringBuilder &builder,
                                                  const computed::AlignSelf &value) noexcept
  {
    using Kind = computed::AlignSelf::Kind;
    switch (value.Alternative())
    {
      case Kind::Auto: builder.Append(u8"auto"); return;
      case Kind::Positioned:
        if (auto overflow = value.Overflow())
        {
          css::Serialise(builder, *overflow);
          builder.Append(u8' ');
        }
        css::Serialise(builder, *value.Positioned());
        return;
      case Kind::Stretch: builder.Append(u8"stretch"); return;
      case Kind::Baseline:
        // `first baseline` serialises as `baseline`, its shortest form.
        if (!value.IsFirstBaseline())
        {
          builder.Append(u8"last ");
        }
        builder.Append(u8"baseline");
        return;
      case Kind::AnchorCenter: builder.Append(u8"anchor-center"); return;
    }
  }
}
