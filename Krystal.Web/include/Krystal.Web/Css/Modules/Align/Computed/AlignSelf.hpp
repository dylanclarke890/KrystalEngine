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
#include "Krystal.Web/Rendering/Style/StyleSelfAlignmentData.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  // <'align-self'> = auto | normal | stretch | <baseline-position> | <overflow-position>? <self-position>
  // https://drafts.csswg.org/css-align/#propdef-align-self
  // Additional values, `anchor-center` and `dialog` added to <self-position> by CSS Anchor Positioning.
  // FIXME: Add support for `dialog`.
  // https://drafts.csswg.org/css-anchor-position-1/#anchor-center
  struct AlignSelf
  {
    constexpr AlignSelf(keywords::Auto) noexcept;

    constexpr AlignSelf(keywords::Normal) noexcept;

    constexpr AlignSelf(keywords::Stretch) noexcept;

    constexpr AlignSelf(keywords::Baseline, Maybe<BaselineAlignmentPreference> = null) noexcept;

    constexpr AlignSelf(keywords::Center, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignSelf(keywords::Start, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignSelf(keywords::End, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignSelf(keywords::SelfStart, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignSelf(keywords::SelfEnd, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignSelf(keywords::FlexStart, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignSelf(keywords::FlexEnd, Maybe<OverflowPosition> = null) noexcept;

    constexpr AlignSelf(keywords::AnchorCenter, Maybe<OverflowPosition> = null) noexcept;

    KRYS_NODISCARD constexpr bool IsAuto() const noexcept
    {
      return Primary() == PrimaryKind::Auto;
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return Primary() == PrimaryKind::Normal;
    }

    KRYS_NODISCARD constexpr bool IsStretch() const noexcept
    {
      return Primary() == PrimaryKind::Stretch;
    }

    KRYS_NODISCARD constexpr bool IsBaseline() const noexcept
    {
      return Primary() == PrimaryKind::Baseline;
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

    KRYS_NODISCARD constexpr bool IsSelfStart() const noexcept
    {
      return Primary() == PrimaryKind::SelfStart;
    }

    KRYS_NODISCARD constexpr bool IsSelfEnd() const noexcept
    {
      return Primary() == PrimaryKind::SelfEnd;
    }

    KRYS_NODISCARD constexpr bool IsFlexStart() const noexcept
    {
      return Primary() == PrimaryKind::FlexStart;
    }

    KRYS_NODISCARD constexpr bool IsFlexEnd() const noexcept
    {
      return Primary() == PrimaryKind::FlexEnd;
    }

    KRYS_NODISCARD constexpr bool IsAnchorCenter() const noexcept
    {
      return Primary() == PrimaryKind::AnchorCenter;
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

    KRYS_NODISCARD constexpr bool operator==(const AlignSelf &) const noexcept = default;

    KRYS_NODISCARD StyleSelfAlignmentData Resolve(Maybe<StyleSelfAlignmentData> = null) const noexcept;

  private:
    enum class PrimaryKind : uint8
    {
      Auto,
      Normal,
      Stretch,
      Baseline,
      Center,
      Start,
      End,
      SelfStart,
      SelfEnd,
      FlexStart,
      FlexEnd,
      AnchorCenter,
    };

    KRYS_NODISCARD constexpr static bool CanHaveBaselinePosition(PrimaryKind) noexcept;

    KRYS_NODISCARD constexpr static bool CanHaveOverflowPosition(PrimaryKind) noexcept;

    constexpr AlignSelf(PrimaryKind) noexcept;

    constexpr AlignSelf(PrimaryKind, Maybe<BaselineAlignmentPreference>) noexcept;

    constexpr AlignSelf(PrimaryKind, Maybe<OverflowPosition>) noexcept;

    KRYS_NODISCARD constexpr PrimaryKind Primary() const noexcept;

    KRYS_NODISCARD constexpr BaselineAlignmentPreferenceKind GetBaselineAlignmentPreference() const noexcept;

    KRYS_NODISCARD constexpr OverflowPositionKind GetOverflowPosition() const noexcept;

    uint8 _primary : 4 {static_cast<uint8>(PrimaryKind::Normal)};
    uint8 _secondary : 2 {
      0}; // unused, BaselineAlignmentPreferenceKind or OverflowPositionKind, depending on value of _primary
  };

  static_assert(sizeof(AlignSelf) == 1);

  constexpr AlignSelf::AlignSelf(keywords::Auto) noexcept : AlignSelf {PrimaryKind::Auto}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::Normal) noexcept : AlignSelf {PrimaryKind::Normal}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::Stretch) noexcept : AlignSelf {PrimaryKind::Stretch}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::Baseline, Maybe<BaselineAlignmentPreference> preference) noexcept
      : AlignSelf {PrimaryKind::Baseline, preference}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::Center, Maybe<OverflowPosition> overflow) noexcept
      : AlignSelf {PrimaryKind::Center, overflow}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::Start, Maybe<OverflowPosition> overflow) noexcept
      : AlignSelf {PrimaryKind::Start, overflow}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::End, Maybe<OverflowPosition> overflow) noexcept
      : AlignSelf {PrimaryKind::End, overflow}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::SelfStart, Maybe<OverflowPosition> overflow) noexcept
      : AlignSelf {PrimaryKind::SelfStart, overflow}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::SelfEnd, Maybe<OverflowPosition> overflow) noexcept
      : AlignSelf {PrimaryKind::SelfEnd, overflow}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::FlexStart, Maybe<OverflowPosition> overflow) noexcept
      : AlignSelf {PrimaryKind::FlexStart, overflow}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::FlexEnd, Maybe<OverflowPosition> overflow) noexcept
      : AlignSelf {PrimaryKind::FlexEnd, overflow}
  {
  }

  constexpr AlignSelf::AlignSelf(keywords::AnchorCenter, Maybe<OverflowPosition> overflow) noexcept
      : AlignSelf {PrimaryKind::AnchorCenter, overflow}
  {
  }

  constexpr AlignSelf::AlignSelf(PrimaryKind primary) noexcept : _primary {static_cast<uint8>(primary)}
  {
    krys_debug_assert(!CanHaveBaselinePosition(primary));
    krys_debug_assert(!CanHaveOverflowPosition(primary));
  }

  constexpr AlignSelf::AlignSelf(PrimaryKind primary, Maybe<BaselineAlignmentPreference> preference) noexcept
      : _primary {static_cast<uint8>(primary)}, _secondary {static_cast<uint8>(ComputeKind(preference))}
  {
    krys_debug_assert(CanHaveBaselinePosition(primary));
  }

  constexpr AlignSelf::AlignSelf(PrimaryKind primary, Maybe<OverflowPosition> overflow) noexcept
      : _primary {static_cast<uint8>(primary)}, _secondary {static_cast<uint8>(ComputeKind(overflow))}
  {
    krys_debug_assert(CanHaveOverflowPosition(primary));
  }

  constexpr AlignSelf::PrimaryKind AlignSelf::Primary() const noexcept
  {
    return static_cast<PrimaryKind>(_primary);
  }

  constexpr BaselineAlignmentPreferenceKind AlignSelf::GetBaselineAlignmentPreference() const noexcept
  {
    krys_assert(CanHaveBaselinePosition(Primary()));
    return static_cast<BaselineAlignmentPreferenceKind>(_secondary);
  }

  constexpr OverflowPositionKind AlignSelf::GetOverflowPosition() const noexcept
  {
    krys_assert(CanHaveOverflowPosition(Primary()));
    return static_cast<OverflowPositionKind>(_secondary);
  }

  constexpr bool AlignSelf::CanHaveBaselinePosition(PrimaryKind primary) noexcept
  {
    return primary == PrimaryKind::Baseline;
  }

  constexpr bool AlignSelf::CanHaveOverflowPosition(PrimaryKind primary) noexcept
  {
    switch (primary)
    {
      case PrimaryKind::Auto:
      case PrimaryKind::Normal:
      case PrimaryKind::Stretch:
      case PrimaryKind::Baseline:     return false;
      case PrimaryKind::Center:
      case PrimaryKind::Start:
      case PrimaryKind::End:
      case PrimaryKind::SelfStart:
      case PrimaryKind::SelfEnd:
      case PrimaryKind::FlexStart:
      case PrimaryKind::FlexEnd:
      case PrimaryKind::AnchorCenter: return true;
    }
    krys_unreachable();
  }

  template <typename... F>
  constexpr decltype(auto) AlignSelf::SwitchOn(F &&...f) const
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    switch (Primary())
    {
      case PrimaryKind::Auto:    return visitor(keywords::Auto {});
      case PrimaryKind::Normal:  return visitor(keywords::Normal {});
      case PrimaryKind::Stretch: return visitor(keywords::Stretch {});
      case PrimaryKind::Baseline:
        return VisitBaselineAlignmentPreference(keywords::Baseline {}, GetBaselineAlignmentPreference(),
                                                visitor);
      case PrimaryKind::Center:
        return VisitOverflowPosition(keywords::Center {}, GetOverflowPosition(), visitor);
      case PrimaryKind::Start:
        return VisitOverflowPosition(keywords::Start {}, GetOverflowPosition(), visitor);
      case PrimaryKind::End: return VisitOverflowPosition(keywords::End {}, GetOverflowPosition(), visitor);
      case PrimaryKind::SelfStart:
        return VisitOverflowPosition(keywords::SelfStart {}, GetOverflowPosition(), visitor);
      case PrimaryKind::SelfEnd:
        return VisitOverflowPosition(keywords::SelfEnd {}, GetOverflowPosition(), visitor);
      case PrimaryKind::FlexStart:
        return VisitOverflowPosition(keywords::FlexStart {}, GetOverflowPosition(), visitor);
      case PrimaryKind::FlexEnd:
        return VisitOverflowPosition(keywords::FlexEnd {}, GetOverflowPosition(), visitor);
      case PrimaryKind::AnchorCenter:
        return VisitOverflowPosition(keywords::AnchorCenter {}, GetOverflowPosition(), visitor);
    }
    krys_unreachable();
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::AlignSelf>
  {
    KRYS_NODISCARD css::computed::AlignSelf operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::AlignSelf>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::AlignSelf &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::AlignSelf)
