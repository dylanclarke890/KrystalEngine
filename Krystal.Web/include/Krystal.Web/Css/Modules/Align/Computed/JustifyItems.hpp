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
#include "Krystal.Web/Css/Modules/Align/Computed/LegacyPosition.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/OverflowPosition.hpp"
#include "Krystal.Web/Rendering/Style/StyleSelfAlignmentData.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  // <'justify-items'> = normal | stretch | <baseline-position> | <overflow-position>? [ <self-position> |
  // left | right ] | legacy | legacy && [ left | right | center ]
  // https://drafts.csswg.org/css-align/#propdef-justify-items
  // Additional values, `anchor-center` and `dialog` added to <self-position> by CSS Anchor Positioning.
  // FIXME: Add support for `dialog`.
  // https://drafts.csswg.org/css-anchor-position-1/#anchor-center
  struct JustifyItems
  {
    constexpr JustifyItems(keywords::Normal) noexcept;

    constexpr JustifyItems(keywords::Stretch) noexcept;

    constexpr JustifyItems(keywords::Baseline, Maybe<BaselineAlignmentPreference> = null) noexcept;

    constexpr JustifyItems(keywords::Center, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyItems(keywords::Start, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyItems(keywords::End, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyItems(keywords::SelfStart, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyItems(keywords::SelfEnd, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyItems(keywords::FlexStart, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyItems(keywords::FlexEnd, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyItems(keywords::Left, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyItems(keywords::Right, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyItems(keywords::AnchorCenter, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyItems(keywords::Legacy, Maybe<LegacyPosition> = null) noexcept;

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

    KRYS_NODISCARD constexpr bool IsLeft() const noexcept
    {
      return Primary() == PrimaryKind::Left;
    }

    KRYS_NODISCARD constexpr bool IsRight() const noexcept
    {
      return Primary() == PrimaryKind::Right;
    }

    KRYS_NODISCARD constexpr bool IsAnchorCenter() const noexcept
    {
      return Primary() == PrimaryKind::AnchorCenter;
    }

    KRYS_NODISCARD constexpr bool IsLegacy() const noexcept
    {
      return Primary() == PrimaryKind::Legacy;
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

    KRYS_NODISCARD constexpr bool IsLegacyNone() const noexcept
    {
      return Primary() == PrimaryKind::Legacy && GetLegacyPosition() == LegacyPositionKind::None;
    }

    KRYS_NODISCARD constexpr bool IsLegacyLeft() const noexcept
    {
      return Primary() == PrimaryKind::Legacy && GetLegacyPosition() == LegacyPositionKind::Left;
    }

    KRYS_NODISCARD constexpr bool IsLegacyRight() const noexcept
    {
      return Primary() == PrimaryKind::Legacy && GetLegacyPosition() == LegacyPositionKind::Right;
    }

    KRYS_NODISCARD constexpr bool IsLegacyCenter() const noexcept
    {
      return Primary() == PrimaryKind::Legacy && GetLegacyPosition() == LegacyPositionKind::Center;
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...) const;

    KRYS_NODISCARD constexpr bool operator==(const JustifyItems &) const noexcept = default;

    KRYS_NODISCARD StyleSelfAlignmentData Resolve(Maybe<StyleSelfAlignmentData> = null) const noexcept;

  private:
    enum class PrimaryKind : uint8
    {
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
      Left,
      Right,
      AnchorCenter,
      Legacy,
    };

    KRYS_NODISCARD constexpr static bool CanHaveBaselinePosition(PrimaryKind) noexcept;

    KRYS_NODISCARD constexpr static bool CanHaveOverflowPosition(PrimaryKind) noexcept;

    KRYS_NODISCARD constexpr static bool CanHaveLegacyPosition(PrimaryKind) noexcept;

    constexpr JustifyItems(PrimaryKind) noexcept;

    constexpr JustifyItems(PrimaryKind, Maybe<BaselineAlignmentPreference>) noexcept;

    constexpr JustifyItems(PrimaryKind, Maybe<OverflowPosition>) noexcept;

    constexpr JustifyItems(PrimaryKind, Maybe<LegacyPosition>) noexcept;

    KRYS_NODISCARD constexpr PrimaryKind Primary() const noexcept;

    KRYS_NODISCARD constexpr BaselineAlignmentPreferenceKind GetBaselineAlignmentPreference() const noexcept;

    KRYS_NODISCARD constexpr OverflowPositionKind GetOverflowPosition() const noexcept;

    KRYS_NODISCARD constexpr LegacyPositionKind GetLegacyPosition() const noexcept;

    uint8 _primary : 4 {static_cast<uint8>(PrimaryKind::Normal)};
    uint8 _secondary : 2 {0}; // unused, BaselineAlignmentPreferenceKind, OverflowPositionKind or
                              // LegacyPositionKind, depending on value of _primary
  };

  static_assert(sizeof(JustifyItems) == 1);

  constexpr JustifyItems::JustifyItems(keywords::Normal) noexcept : JustifyItems {PrimaryKind::Normal}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::Stretch) noexcept : JustifyItems {PrimaryKind::Stretch}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::Baseline,
                                       Maybe<BaselineAlignmentPreference> preference) noexcept
      : JustifyItems {PrimaryKind::Baseline, preference}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::Center, Maybe<OverflowPosition> overflow) noexcept
      : JustifyItems {PrimaryKind::Center, overflow}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::Start, Maybe<OverflowPosition> overflow) noexcept
      : JustifyItems {PrimaryKind::Start, overflow}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::End, Maybe<OverflowPosition> overflow) noexcept
      : JustifyItems {PrimaryKind::End, overflow}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::SelfStart, Maybe<OverflowPosition> overflow) noexcept
      : JustifyItems {PrimaryKind::SelfStart, overflow}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::SelfEnd, Maybe<OverflowPosition> overflow) noexcept
      : JustifyItems {PrimaryKind::SelfEnd, overflow}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::FlexStart, Maybe<OverflowPosition> overflow) noexcept
      : JustifyItems {PrimaryKind::FlexStart, overflow}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::FlexEnd, Maybe<OverflowPosition> overflow) noexcept
      : JustifyItems {PrimaryKind::FlexEnd, overflow}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::Left, Maybe<OverflowPosition> overflow) noexcept
      : JustifyItems {PrimaryKind::Left, overflow}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::Right, Maybe<OverflowPosition> overflow) noexcept
      : JustifyItems {PrimaryKind::Right, overflow}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::AnchorCenter, Maybe<OverflowPosition> overflow) noexcept
      : JustifyItems {PrimaryKind::AnchorCenter, overflow}
  {
  }

  constexpr JustifyItems::JustifyItems(keywords::Legacy, Maybe<LegacyPosition> position) noexcept
      : JustifyItems {PrimaryKind::Legacy, position}
  {
  }

  constexpr JustifyItems::JustifyItems(PrimaryKind primary) noexcept : _primary {static_cast<uint8>(primary)}
  {
    krys_debug_assert(!CanHaveBaselinePosition(primary));
    krys_debug_assert(!CanHaveOverflowPosition(primary));
    krys_debug_assert(!CanHaveLegacyPosition(primary));
  }

  constexpr JustifyItems::JustifyItems(PrimaryKind primary,
                                       Maybe<BaselineAlignmentPreference> preference) noexcept
      : _primary {static_cast<uint8>(primary)}, _secondary {static_cast<uint8>(ComputeKind(preference))}
  {
    krys_debug_assert(CanHaveBaselinePosition(primary));
  }

  constexpr JustifyItems::JustifyItems(PrimaryKind primary, Maybe<OverflowPosition> overflow) noexcept
      : _primary {static_cast<uint8>(primary)}, _secondary {static_cast<uint8>(ComputeKind(overflow))}
  {
    krys_debug_assert(CanHaveOverflowPosition(primary));
  }

  constexpr JustifyItems::JustifyItems(PrimaryKind primary, Maybe<LegacyPosition> position) noexcept
      : _primary {static_cast<uint8>(primary)}, _secondary {static_cast<uint8>(ComputeKind(position))}
  {
    krys_debug_assert(CanHaveLegacyPosition(primary));
  }

  constexpr JustifyItems::PrimaryKind JustifyItems::Primary() const noexcept
  {
    return static_cast<PrimaryKind>(_primary);
  }

  constexpr BaselineAlignmentPreferenceKind JustifyItems::GetBaselineAlignmentPreference() const noexcept
  {
    krys_assert(CanHaveBaselinePosition(Primary()));
    return static_cast<BaselineAlignmentPreferenceKind>(_secondary);
  }

  constexpr OverflowPositionKind JustifyItems::GetOverflowPosition() const noexcept
  {
    krys_assert(CanHaveOverflowPosition(Primary()));
    return static_cast<OverflowPositionKind>(_secondary);
  }

  constexpr LegacyPositionKind JustifyItems::GetLegacyPosition() const noexcept
  {
    krys_assert(CanHaveLegacyPosition(Primary()));
    return static_cast<LegacyPositionKind>(_secondary);
  }

  constexpr bool JustifyItems::CanHaveBaselinePosition(PrimaryKind primary) noexcept
  {
    return primary == PrimaryKind::Baseline;
  }

  constexpr bool JustifyItems::CanHaveOverflowPosition(PrimaryKind primary) noexcept
  {
    switch (primary)
    {
      case PrimaryKind::Normal:
      case PrimaryKind::Stretch:
      case PrimaryKind::Baseline:
      case PrimaryKind::Legacy:       return false;
      case PrimaryKind::Center:
      case PrimaryKind::Start:
      case PrimaryKind::End:
      case PrimaryKind::SelfStart:
      case PrimaryKind::SelfEnd:
      case PrimaryKind::FlexStart:
      case PrimaryKind::FlexEnd:
      case PrimaryKind::Left:
      case PrimaryKind::Right:
      case PrimaryKind::AnchorCenter: return true;
    }
    krys_unreachable();
  }

  constexpr bool JustifyItems::CanHaveLegacyPosition(PrimaryKind primary) noexcept
  {
    return primary == PrimaryKind::Legacy;
  }

  template <typename... F>
  constexpr decltype(auto) JustifyItems::SwitchOn(F &&...f) const
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    switch (Primary())
    {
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
      case PrimaryKind::Left: return VisitOverflowPosition(keywords::Left {}, GetOverflowPosition(), visitor);
      case PrimaryKind::Right:
        return VisitOverflowPosition(keywords::Right {}, GetOverflowPosition(), visitor);
      case PrimaryKind::AnchorCenter:
        return VisitOverflowPosition(keywords::AnchorCenter {}, GetOverflowPosition(), visitor);
      case PrimaryKind::Legacy: return VisitLegacyPosition(keywords::Legacy {}, GetLegacyPosition(), visitor);
    }
    krys_unreachable();
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::JustifyItems>
  {
    KRYS_NODISCARD css::computed::JustifyItems operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::JustifyItems>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::JustifyItems &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::JustifyItems)
