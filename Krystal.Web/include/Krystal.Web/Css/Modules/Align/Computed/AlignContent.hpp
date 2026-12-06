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

#pragma once

#include "Krystal.Web/Css/Modules/Align/Computed/BaselineAlignmentPreference.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/OverflowPosition.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "Krystal.Web/Rendering/Style/StyleContentAlignmentData.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  // <'align-content'> = normal | <baseline-position> | <content-distribution> | <overflow-position>?
  // <content-position> https://drafts.csswg.org/css-align/#propdef-align-content
  struct AlignContent
  {
    constexpr AlignContent(keywords::Normal) noexcept;

    constexpr AlignContent(keywords::Baseline, Maybe<BaselineAlignmentPreference> = null) noexcept;

    constexpr AlignContent(keywords::SpaceBetween) noexcept;

    constexpr AlignContent(keywords::SpaceAround) noexcept;

    constexpr AlignContent(keywords::SpaceEvenly) noexcept;

    constexpr AlignContent(keywords::Stretch) noexcept;

    constexpr AlignContent(keywords::Center, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignContent(keywords::Start, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignContent(keywords::End, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignContent(keywords::FlexStart, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignContent(keywords::FlexEnd, Maybe<OverflowPosition> = null) noexcept;

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return Primary() == PrimaryKind::Normal;
    }

    KRYS_NODISCARD constexpr bool IsBaseline() const noexcept
    {
      return Primary() == PrimaryKind::Baseline;
    }

    KRYS_NODISCARD constexpr bool IsSpaceBetween() const noexcept
    {
      return Primary() == PrimaryKind::SpaceBetween;
    }

    KRYS_NODISCARD constexpr bool IsSpaceAround() const noexcept
    {
      return Primary() == PrimaryKind::SpaceAround;
    }

    KRYS_NODISCARD constexpr bool IsSpaceEvenly() const noexcept
    {
      return Primary() == PrimaryKind::SpaceEvenly;
    }

    KRYS_NODISCARD constexpr bool IsStretch() const noexcept
    {
      return Primary() == PrimaryKind::Stretch;
    }

    KRYS_NODISCARD constexpr bool IsCenter() const noexcept
    {
      return Primary() == PrimaryKind::Center;
    }

    KRYS_NODISCARD constexpr bool IsStart() const noexcept
    {
      return Primary() == PrimaryKind::Start;
    }

    KRYS_NODISCARD constexpr bool IsEnd() const noexcept
    {
      return Primary() == PrimaryKind::End;
    }

    KRYS_NODISCARD constexpr bool IsFlexStart() const noexcept
    {
      return Primary() == PrimaryKind::FlexStart;
    }

    KRYS_NODISCARD constexpr bool IsFlexEnd() const noexcept
    {
      return Primary() == PrimaryKind::FlexEnd;
    }

    KRYS_NODISCARD constexpr bool IsFirstBaseline() const noexcept
    {
      return Primary() == PrimaryKind::Baseline
             && GetBaselineAlignmentPreference() == BaselineAlignmentPreferenceKind::First;
    }

    KRYS_NODISCARD constexpr bool IsLastBaseline() const noexcept
    {
      return Primary() == PrimaryKind::Baseline
             && GetBaselineAlignmentPreference() == BaselineAlignmentPreferenceKind::Last;
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...) const;

    KRYS_NODISCARD constexpr bool operator==(const AlignContent &) const noexcept = default;

    KRYS_NODISCARD StyleContentAlignmentData Resolve(Maybe<StyleContentAlignmentData> = null) const noexcept;

  private:
    enum class PrimaryKind : uint8
    {
      Normal,
      Baseline,
      SpaceBetween,
      SpaceAround,
      SpaceEvenly,
      Stretch,
      Center,
      Start,
      End,
      FlexStart,
      FlexEnd,
    };

    KRYS_NODISCARD constexpr static bool CanHaveBaselinePosition(PrimaryKind) noexcept;

    KRYS_NODISCARD constexpr static bool IsContentPosition(PrimaryKind) noexcept;

    constexpr AlignContent(PrimaryKind) noexcept;

    constexpr AlignContent(PrimaryKind, Maybe<BaselineAlignmentPreference>) noexcept;

    constexpr AlignContent(PrimaryKind, Maybe<OverflowPosition>) noexcept;

    KRYS_NODISCARD constexpr PrimaryKind Primary() const noexcept;

    KRYS_NODISCARD constexpr BaselineAlignmentPreferenceKind GetBaselineAlignmentPreference() const noexcept;

    KRYS_NODISCARD constexpr OverflowPositionKind GetOverflowPosition() const noexcept;

    uint8 _primary : 4 {static_cast<uint8>(PrimaryKind::Normal)};
    uint8 _secondary : 2 {
      0}; // unused, BaselineAlignmentPreferenceKind or OverflowPositionKind, depending on value of _primary
  };

  static_assert(sizeof(AlignContent) == 1);

  constexpr AlignContent::AlignContent(keywords::Normal) noexcept : AlignContent {PrimaryKind::Normal}
  {
  }

  constexpr AlignContent::AlignContent(keywords::Baseline,
                                       Maybe<BaselineAlignmentPreference> preference) noexcept
      : AlignContent {PrimaryKind::Baseline, preference}
  {
  }

  constexpr AlignContent::AlignContent(keywords::SpaceBetween) noexcept
      : AlignContent {PrimaryKind::SpaceBetween}
  {
  }

  constexpr AlignContent::AlignContent(keywords::SpaceAround) noexcept
      : AlignContent {PrimaryKind::SpaceAround}
  {
  }

  constexpr AlignContent::AlignContent(keywords::SpaceEvenly) noexcept
      : AlignContent {PrimaryKind::SpaceEvenly}
  {
  }

  constexpr AlignContent::AlignContent(keywords::Stretch) noexcept : AlignContent {PrimaryKind::Stretch}
  {
  }

  constexpr AlignContent::AlignContent(keywords::Center, Maybe<OverflowPosition> overflow) noexcept
      : AlignContent {PrimaryKind::Center, overflow}
  {
  }

  constexpr AlignContent::AlignContent(keywords::Start, Maybe<OverflowPosition> overflow) noexcept
      : AlignContent {PrimaryKind::Start, overflow}
  {
  }

  constexpr AlignContent::AlignContent(keywords::End, Maybe<OverflowPosition> overflow) noexcept
      : AlignContent {PrimaryKind::End, overflow}
  {
  }

  constexpr AlignContent::AlignContent(keywords::FlexStart, Maybe<OverflowPosition> overflow) noexcept
      : AlignContent {PrimaryKind::FlexStart, overflow}
  {
  }

  constexpr AlignContent::AlignContent(keywords::FlexEnd, Maybe<OverflowPosition> overflow) noexcept
      : AlignContent {PrimaryKind::FlexEnd, overflow}
  {
  }

  constexpr AlignContent::AlignContent(PrimaryKind primary) noexcept : _primary {static_cast<uint8>(primary)}
  {
    krys_debug_assert(!CanHaveBaselinePosition(primary));
    krys_debug_assert(!IsContentPosition(primary));
  }

  constexpr AlignContent::AlignContent(PrimaryKind primary,
                                       Maybe<BaselineAlignmentPreference> preference) noexcept
      : _primary {static_cast<uint8>(primary)}, _secondary {static_cast<uint8>(ComputeKind(preference))}
  {
    krys_debug_assert(CanHaveBaselinePosition(primary));
  }

  constexpr AlignContent::AlignContent(PrimaryKind primary, Maybe<OverflowPosition> overflow) noexcept
      : _primary {static_cast<uint8>(primary)}, _secondary {static_cast<uint8>(ComputeKind(overflow))}
  {
    krys_debug_assert(IsContentPosition(primary));
  }

  constexpr AlignContent::PrimaryKind AlignContent::Primary() const noexcept
  {
    return static_cast<PrimaryKind>(_primary);
  }

  constexpr BaselineAlignmentPreferenceKind AlignContent::GetBaselineAlignmentPreference() const noexcept
  {
    krys_assert(CanHaveBaselinePosition(Primary()));
    return static_cast<BaselineAlignmentPreferenceKind>(_secondary);
  }

  constexpr OverflowPositionKind AlignContent::GetOverflowPosition() const noexcept
  {
    krys_assert(IsContentPosition(Primary()));
    return static_cast<OverflowPositionKind>(_secondary);
  }

  constexpr bool AlignContent::CanHaveBaselinePosition(PrimaryKind primary) noexcept
  {
    return primary == PrimaryKind::Baseline;
  }

  constexpr bool AlignContent::IsContentPosition(PrimaryKind primary) noexcept
  {
    switch (primary)
    {
      case PrimaryKind::Normal:
      case PrimaryKind::Baseline:
      case PrimaryKind::SpaceBetween:
      case PrimaryKind::SpaceAround:
      case PrimaryKind::SpaceEvenly:
      case PrimaryKind::Stretch:      return false;
      case PrimaryKind::Center:
      case PrimaryKind::Start:
      case PrimaryKind::End:
      case PrimaryKind::FlexStart:
      case PrimaryKind::FlexEnd:      return true;
    }
    krys_unreachable();
  }

  template <typename... F>
  constexpr decltype(auto) AlignContent::SwitchOn(F &&...f) const
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    switch (Primary())
    {
      case PrimaryKind::Normal: return visitor(keywords::Normal {});
      case PrimaryKind::Baseline:
        return VisitBaselineAlignmentPreference(keywords::Baseline {}, GetBaselineAlignmentPreference(),
                                                visitor);
      case PrimaryKind::SpaceBetween: return visitor(keywords::SpaceBetween {});
      case PrimaryKind::SpaceAround:  return visitor(keywords::SpaceAround {});
      case PrimaryKind::SpaceEvenly:  return visitor(keywords::SpaceEvenly {});
      case PrimaryKind::Stretch:      return visitor(keywords::Stretch {});
      case PrimaryKind::Center:
        return VisitOverflowPosition(keywords::Center {}, GetOverflowPosition(), visitor);
      case PrimaryKind::Start:
        return VisitOverflowPosition(keywords::Start {}, GetOverflowPosition(), visitor);
      case PrimaryKind::End: return VisitOverflowPosition(keywords::End {}, GetOverflowPosition(), visitor);
      case PrimaryKind::FlexStart:
        return VisitOverflowPosition(keywords::FlexStart {}, GetOverflowPosition(), visitor);
      case PrimaryKind::FlexEnd:
        return VisitOverflowPosition(keywords::FlexEnd {}, GetOverflowPosition(), visitor);
    }
    krys_unreachable();
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::AlignContent>
  {
    KRYS_NODISCARD css::computed::AlignContent operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::AlignContent>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::AlignContent &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::AlignContent)
