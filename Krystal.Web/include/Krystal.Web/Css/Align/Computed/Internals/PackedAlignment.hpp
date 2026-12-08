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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/BaselineAlignmentPreference.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/LegacyPositionKind.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/OverflowPositionKind.hpp"
#include "Krystal.Web/Css/Align/Generic/LegacyPosition.hpp"
#include "Krystal.Web/Css/Align/Generic/OverflowPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include <cstddef>
#include <utility>

namespace krys::web::css::computed
{
  /// @brief What can go with an alignment's keyword.
  enum class AlignmentModifier : uint8
  {
    None,
    /// @brief `last baseline`.
    BaselinePreference,
    /// @brief `safe center`.
    OverflowPosition,
    /// @brief `legacy left`.
    LegacyPosition,
  };

  KRYS_NODISCARD constexpr AlignmentModifier ModifierOfAlignment(ValueId keyword) noexcept
  {
    switch (keyword)
    {
      case ValueId::Auto:
      case ValueId::Normal:
      case ValueId::Stretch:
      case ValueId::SpaceBetween:
      case ValueId::SpaceAround:
      case ValueId::SpaceEvenly:  return AlignmentModifier::None;
      case ValueId::Baseline:     return AlignmentModifier::BaselinePreference;
      case ValueId::Legacy:       return AlignmentModifier::LegacyPosition;
      default:                    return AlignmentModifier::OverflowPosition;
    }
  }

  /// @brief An alignment's keyword and what goes with it.
  struct AlignmentParts
  {
    ValueId Keyword;
    BaselineAlignmentPreferenceKind Baseline {BaselineAlignmentPreferenceKind::First};
    OverflowPositionKind Overflow {OverflowPositionKind::None};
    LegacyPositionKind Legacy {LegacyPositionKind::None};
  };

  /// @brief Whether @p C is one of @p Cs.
  template <ValueId C, ValueId... Cs>
  constexpr inline bool IsAlignmentKeyword = ((C == Cs) || ...);

  /// @brief One of the keywords @p Cs and what goes with it, in a byte.
  template <ValueId... Cs>
  struct PackedAlignment
  {
  private:
    constexpr static Array<ValueId, sizeof...(Cs)> Keywords {Cs...};
    static_assert(sizeof...(Cs) <= 16uz);

    /// @brief An index into `Keywords`.
    uint8 _keyword : 4;
    /// @brief The kind that `ModifierOfAlignment` says goes with the keyword. 0 is the same as without one.
    uint8 _modifier : 2 {0};

  public:
    template <ValueId C>
    requires IsAlignmentKeyword<C, Cs...>
    constexpr PackedAlignment(KeywordValueConstant<C>) noexcept : _keyword {IndexOf(C)}
    {
    }

    template <ValueId C>
    requires(IsAlignmentKeyword<C, Cs...> && ModifierOfAlignment(C) == AlignmentModifier::OverflowPosition)
    constexpr PackedAlignment(KeywordValueConstant<C>, Maybe<OverflowPosition> overflow) noexcept
        : _keyword {IndexOf(C)}, _modifier {static_cast<uint8>(ComputeKind(overflow))}
    {
    }

    constexpr PackedAlignment(keywords::Baseline, Maybe<BaselineAlignmentPreference> preference) noexcept
    requires IsAlignmentKeyword<ValueId::Baseline, Cs...>
        : _keyword {IndexOf(ValueId::Baseline)}, _modifier {static_cast<uint8>(ComputeKind(preference))}
    {
    }

    constexpr PackedAlignment(keywords::Legacy, Maybe<LegacyPosition> position) noexcept
    requires IsAlignmentKeyword<ValueId::Legacy, Cs...>
        : _keyword {IndexOf(ValueId::Legacy)}, _modifier {static_cast<uint8>(ComputeKind(position))}
    {
    }

    KRYS_NODISCARD constexpr bool IsAuto() const noexcept
    requires IsAlignmentKeyword<ValueId::Auto, Cs...>
    {
      return Keyword() == ValueId::Auto;
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return Keyword() == ValueId::Normal;
    }

    KRYS_NODISCARD constexpr bool IsStretch() const noexcept
    {
      return Keyword() == ValueId::Stretch;
    }

    KRYS_NODISCARD constexpr bool IsCenter() const noexcept
    {
      return Keyword() == ValueId::Center;
    }

    KRYS_NODISCARD constexpr bool IsAnchorCenter() const noexcept
    requires IsAlignmentKeyword<ValueId::AnchorCenter, Cs...>
    {
      return Keyword() == ValueId::AnchorCenter;
    }

    KRYS_NODISCARD constexpr bool IsBaseline() const noexcept
    requires IsAlignmentKeyword<ValueId::Baseline, Cs...>
    {
      return Keyword() == ValueId::Baseline;
    }

    KRYS_NODISCARD constexpr bool IsFirstBaseline() const noexcept
    requires IsAlignmentKeyword<ValueId::Baseline, Cs...>
    {
      return IsBaseline() && Parts().Baseline == BaselineAlignmentPreferenceKind::First;
    }

    /// @brief Whether this is `legacy` without a position.
    KRYS_NODISCARD constexpr bool IsLegacyNone() const noexcept
    requires IsAlignmentKeyword<ValueId::Legacy, Cs...>
    {
      return Keyword() == ValueId::Legacy && Parts().Legacy == LegacyPositionKind::None;
    }

    KRYS_NODISCARD constexpr AlignmentParts Parts() const noexcept
    {
      AlignmentParts parts {.Keyword = Keyword()};
      switch (ModifierOfAlignment(parts.Keyword))
      {
        case AlignmentModifier::None: break;
        case AlignmentModifier::BaselinePreference:
          parts.Baseline = static_cast<BaselineAlignmentPreferenceKind>(_modifier);
          break;
        case AlignmentModifier::OverflowPosition:
          parts.Overflow = static_cast<OverflowPositionKind>(_modifier);
          break;
        case AlignmentModifier::LegacyPosition:
          parts.Legacy = static_cast<LegacyPositionKind>(_modifier);
          break;
      }
      return parts;
    }

    /// @brief Calls the function for the keyword, or for a space-separated pair if something goes with it.
    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
      return VisitFrom<0uz>(visitor);
    }

    KRYS_NODISCARD constexpr bool operator==(const PackedAlignment &) const noexcept = default;

  private:
    KRYS_NODISCARD consteval static uint8 IndexOf(ValueId keyword) noexcept
    {
      uint8 index = 0;
      while (Keywords[index] != keyword)
      {
        ++index;
      }
      return index;
    }

    KRYS_NODISCARD constexpr ValueId Keyword() const noexcept
    {
      return Keywords[_keyword];
    }

    template <size_t I>
    constexpr decltype(auto) VisitFrom(auto &visitor) const
    {
      if constexpr (I + 1uz < sizeof...(Cs))
      {
        if (_keyword != I)
        {
          return VisitFrom<I + 1uz>(visitor);
        }
      }

      krys_debug_assert(_keyword == I);
      constexpr auto C = Keywords[I];
      constexpr auto Modifier = ModifierOfAlignment(C);
      if constexpr (Modifier == AlignmentModifier::BaselinePreference)
      {
        return VisitBaselineAlignmentPreference(KeywordValueConstant<C> {}, Parts().Baseline, visitor);
      }
      else if constexpr (Modifier == AlignmentModifier::OverflowPosition)
      {
        return VisitOverflowPosition(KeywordValueConstant<C> {}, Parts().Overflow, visitor);
      }
      else if constexpr (Modifier == AlignmentModifier::LegacyPosition)
      {
        return VisitLegacyPosition(KeywordValueConstant<C> {}, Parts().Legacy, visitor);
      }
      else
      {
        return visitor(KeywordValueConstant<C> {});
      }
    }
  };
}
