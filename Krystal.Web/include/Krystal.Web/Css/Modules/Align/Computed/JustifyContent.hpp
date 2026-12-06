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

#include "Krystal.Web/Css/Modules/Align/Computed/OverflowPosition.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "Krystal.Web/Rendering/Style/StyleContentAlignmentData.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  // <'justify-content'> = normal | <content-distribution> | <overflow-position>? [ <content-position> | left
  // | right ] https://drafts.csswg.org/css-align/#propdef-justify-content
  struct JustifyContent
  {
    constexpr JustifyContent(keywords::Normal) noexcept;

    constexpr JustifyContent(keywords::SpaceBetween) noexcept;

    constexpr JustifyContent(keywords::SpaceAround) noexcept;

    constexpr JustifyContent(keywords::SpaceEvenly) noexcept;

    constexpr JustifyContent(keywords::Stretch) noexcept;

    constexpr JustifyContent(keywords::Center, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyContent(keywords::Start, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyContent(keywords::End, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyContent(keywords::FlexStart, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyContent(keywords::FlexEnd, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyContent(keywords::Left, Maybe<OverflowPosition> = null) noexcept;

    constexpr JustifyContent(keywords::Right, Maybe<OverflowPosition> = null) noexcept;

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return Primary() == PrimaryKind::Normal;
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

    KRYS_NODISCARD constexpr bool IsLeft() const noexcept
    {
      return Primary() == PrimaryKind::Left;
    }

    KRYS_NODISCARD constexpr bool IsRight() const noexcept
    {
      return Primary() == PrimaryKind::Right;
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...) const;

    KRYS_NODISCARD constexpr bool operator==(const JustifyContent &) const noexcept = default;

    KRYS_NODISCARD StyleContentAlignmentData Resolve(Maybe<StyleContentAlignmentData> = null) const noexcept;

  private:
    enum class PrimaryKind : uint8
    {
      Normal,
      SpaceBetween,
      SpaceAround,
      SpaceEvenly,
      Stretch,
      Center,
      Start,
      End,
      FlexStart,
      FlexEnd,
      Left,
      Right,
    };

    KRYS_NODISCARD constexpr static bool IsContentPosition(PrimaryKind) noexcept;

    constexpr JustifyContent(PrimaryKind) noexcept;

    constexpr JustifyContent(PrimaryKind, Maybe<OverflowPosition>) noexcept;

    KRYS_NODISCARD constexpr PrimaryKind Primary() const noexcept;

    KRYS_NODISCARD constexpr OverflowPositionKind GetOverflowPosition() const noexcept;

    uint8 _primary : 4 {static_cast<uint8>(PrimaryKind::Normal)};
    uint8 _secondary : 2 {0}; // unused or OverflowPositionKind, depending on value of _primary
  };

  static_assert(sizeof(JustifyContent) == 1);

  constexpr JustifyContent::JustifyContent(keywords::Normal) noexcept : JustifyContent {PrimaryKind::Normal}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::SpaceBetween) noexcept
      : JustifyContent {PrimaryKind::SpaceBetween}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::SpaceAround) noexcept
      : JustifyContent {PrimaryKind::SpaceAround}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::SpaceEvenly) noexcept
      : JustifyContent {PrimaryKind::SpaceEvenly}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::Stretch) noexcept : JustifyContent {PrimaryKind::Stretch}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::Center, Maybe<OverflowPosition> overflow) noexcept
      : JustifyContent {PrimaryKind::Center, overflow}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::Start, Maybe<OverflowPosition> overflow) noexcept
      : JustifyContent {PrimaryKind::Start, overflow}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::End, Maybe<OverflowPosition> overflow) noexcept
      : JustifyContent {PrimaryKind::End, overflow}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::FlexStart, Maybe<OverflowPosition> overflow) noexcept
      : JustifyContent {PrimaryKind::FlexStart, overflow}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::FlexEnd, Maybe<OverflowPosition> overflow) noexcept
      : JustifyContent {PrimaryKind::FlexEnd, overflow}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::Left, Maybe<OverflowPosition> overflow) noexcept
      : JustifyContent {PrimaryKind::Left, overflow}
  {
  }

  constexpr JustifyContent::JustifyContent(keywords::Right, Maybe<OverflowPosition> overflow) noexcept
      : JustifyContent {PrimaryKind::Right, overflow}
  {
  }

  constexpr JustifyContent::JustifyContent(PrimaryKind primary) noexcept
      : _primary {static_cast<uint8>(primary)}
  {
    krys_debug_assert(!IsContentPosition(primary));
  }

  constexpr JustifyContent::JustifyContent(PrimaryKind primary, Maybe<OverflowPosition> overflow) noexcept
      : _primary {static_cast<uint8>(primary)}, _secondary {static_cast<uint8>(ComputeKind(overflow))}
  {
    krys_debug_assert(IsContentPosition(primary));
  }

  constexpr JustifyContent::PrimaryKind JustifyContent::Primary() const noexcept
  {
    return static_cast<PrimaryKind>(_primary);
  }

  constexpr OverflowPositionKind JustifyContent::GetOverflowPosition() const noexcept
  {
    krys_assert(IsContentPosition(Primary()));
    return static_cast<OverflowPositionKind>(_secondary);
  }

  constexpr bool JustifyContent::IsContentPosition(PrimaryKind primary) noexcept
  {
    switch (primary)
    {
      case PrimaryKind::Normal:
      case PrimaryKind::SpaceBetween:
      case PrimaryKind::SpaceAround:
      case PrimaryKind::SpaceEvenly:
      case PrimaryKind::Stretch:      return false;
      case PrimaryKind::Center:
      case PrimaryKind::Start:
      case PrimaryKind::End:
      case PrimaryKind::FlexStart:
      case PrimaryKind::FlexEnd:
      case PrimaryKind::Left:
      case PrimaryKind::Right:        return true;
    }
    krys_unreachable();
  }

  template <typename... F>
  constexpr decltype(auto) JustifyContent::SwitchOn(F &&...f) const
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    auto visitContentPosition = [&](auto primaryKeyword)
    {
      switch (GetOverflowPosition())
      {
        case OverflowPositionKind::None: return visitor(primaryKeyword);
        case OverflowPositionKind::Unsafe:
          return visitor(SpaceSeparatedTuple {keywords::Unsafe {}, primaryKeyword});
        case OverflowPositionKind::Safe:
          return visitor(SpaceSeparatedTuple {keywords::Safe {}, primaryKeyword});
      }
      krys_unreachable();
    };

    switch (Primary())
    {
      case PrimaryKind::Normal:       return visitor(keywords::Normal {});
      case PrimaryKind::SpaceBetween: return visitor(keywords::SpaceBetween {});
      case PrimaryKind::SpaceAround:  return visitor(keywords::SpaceAround {});
      case PrimaryKind::SpaceEvenly:  return visitor(keywords::SpaceEvenly {});
      case PrimaryKind::Stretch:      return visitor(keywords::Stretch {});
      case PrimaryKind::Center:       return visitContentPosition(keywords::Center {});
      case PrimaryKind::Start:        return visitContentPosition(keywords::Start {});
      case PrimaryKind::End:          return visitContentPosition(keywords::End {});
      case PrimaryKind::FlexStart:    return visitContentPosition(keywords::FlexStart {});
      case PrimaryKind::FlexEnd:      return visitContentPosition(keywords::FlexEnd {});
      case PrimaryKind::Left:         return visitContentPosition(keywords::Left {});
      case PrimaryKind::Right:        return visitContentPosition(keywords::Right {});
    }
    krys_unreachable();
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::JustifyContent>
  {
    KRYS_NODISCARD css::computed::JustifyContent operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::JustifyContent>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::JustifyContent &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::JustifyContent)
