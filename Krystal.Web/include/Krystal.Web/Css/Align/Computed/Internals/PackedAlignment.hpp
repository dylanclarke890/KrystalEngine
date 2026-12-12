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
#include "Krystal.Web/Css/Align/Specified/Types/LegacyPosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/OverflowPosition.hpp"
#include "Krystal.Web/Css/Align/Used/OverflowAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include <cstddef>
#include <utility>

namespace krys::web::css::computed
{
  // <baseline-position-preference> = first | last
  // https://drafts.csswg.org/css-align/#baseline-alignment-preference
  using BaselineAlignmentPreference = Variant<keywords::First, keywords::Last>;

  // Used by alignment types in bitfields.
  enum class BaselineAlignmentPreferenceKind : bool
  {
    First,
    Last,
  };

  KRYS_NODISCARD constexpr BaselineAlignmentPreferenceKind
    ComputeKind(Maybe<BaselineAlignmentPreference> preference) noexcept
  {
    if (!preference)
    {
      return BaselineAlignmentPreferenceKind::First;
    }
    return krys::SwitchOn(
      *preference, [](keywords::First) { return BaselineAlignmentPreferenceKind::First; },
      [](keywords::Last) { return BaselineAlignmentPreferenceKind::Last; });
  }

  constexpr decltype(auto) VisitBaselineAlignmentPreference(auto &&primaryKeyword,
                                                            BaselineAlignmentPreferenceKind kind,
                                                            auto &&visitor) noexcept
  {
    switch (kind)
    {
      case BaselineAlignmentPreferenceKind::First: return visitor(primaryKeyword);
      case BaselineAlignmentPreferenceKind::Last:
        return visitor(CreateSpaceSeparated(keywords::Last {}, primaryKeyword));
    }
    krys_unreachable();
  }

  // Used by alignment types in bitfields.
  enum class OverflowPositionKind : uint8
  {
    None,
    Unsafe,
    Safe,
  };

  KRYS_NODISCARD constexpr OverflowPositionKind
    ComputeKind(Maybe<specified::OverflowPosition> overflow) noexcept
  {
    if (!overflow)
    {
      return OverflowPositionKind::None;
    }
    return krys::SwitchOn(
      *overflow, [](keywords::Unsafe) { return OverflowPositionKind::Unsafe; },
      [](keywords::Safe) { return OverflowPositionKind::Safe; });
  }

  KRYS_NODISCARD constexpr css::used::OverflowAlignment
    ToOverflowAlignment(OverflowPositionKind overflow) noexcept
  {
    switch (overflow)
    {
      case OverflowPositionKind::None:   return css::used::OverflowAlignment::Default;
      case OverflowPositionKind::Unsafe: return css::used::OverflowAlignment::Unsafe;
      case OverflowPositionKind::Safe:   return css::used::OverflowAlignment::Safe;
    }
    krys_unreachable();
  }

  constexpr decltype(auto) VisitOverflowPosition(auto &&primaryKeyword, OverflowPositionKind kind,
                                                 auto &&visitor) noexcept
  {
    switch (kind)
    {
      case OverflowPositionKind::None: return visitor(primaryKeyword);
      case OverflowPositionKind::Unsafe:
        return visitor(CreateSpaceSeparated(keywords::Unsafe {}, primaryKeyword));
      case OverflowPositionKind::Safe:
        return visitor(CreateSpaceSeparated(keywords::Safe {}, primaryKeyword));
    }
    krys_unreachable();
  }

  // Used by alignment types in bitfields.
  enum class LegacyPositionKind : uint8
  {
    None,
    Left,
    Right,
    Center,
  };

  KRYS_NODISCARD constexpr LegacyPositionKind ComputeKind(Maybe<specified::LegacyPosition> position) noexcept
  {
    if (!position)
    {
      return LegacyPositionKind::None;
    }
    return krys::SwitchOn(
      *position, [](keywords::Left) { return LegacyPositionKind::Left; }, [](keywords::Right)
      { return LegacyPositionKind::Right; }, [](keywords::Center) { return LegacyPositionKind::Center; });
  }

  constexpr decltype(auto) VisitLegacyPosition(auto &&primaryKeyword, LegacyPositionKind kind,
                                               auto &&visitor) noexcept
  {
    switch (kind)
    {
      case LegacyPositionKind::None:
        // `legacy` on its own computes to `normal`.
        // https://drafts.csswg.org/css-align/#valdef-justify-items-legacy
        return visitor(keywords::Normal {});
      case LegacyPositionKind::Left: return visitor(CreateSpaceSeparated(primaryKeyword, keywords::Left {}));
      case LegacyPositionKind::Right:
        return visitor(CreateSpaceSeparated(primaryKeyword, keywords::Right {}));
      case LegacyPositionKind::Center:
        return visitor(CreateSpaceSeparated(primaryKeyword, keywords::Center {}));
    }
    krys_unreachable();
  }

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

  KRYS_NODISCARD constexpr AlignmentModifier ModifierOfAlignment(KeywordId keyword) noexcept
  {
    switch (keyword)
    {
      case KeywordId::Auto:
      case KeywordId::Stretch:
      case KeywordId::SpaceBetween:
      case KeywordId::SpaceAround:
      case KeywordId::SpaceEvenly:  return AlignmentModifier::None;
      case KeywordId::Baseline:     return AlignmentModifier::BaselinePreference;
      case KeywordId::Legacy:       return AlignmentModifier::LegacyPosition;
      // `normal` too: the -self properties take `safe normal`.
      default:                      return AlignmentModifier::OverflowPosition;
    }
  }

  /// @brief An alignment's keyword and what goes with it.
  struct AlignmentParts
  {
    KeywordId Keyword;
    BaselineAlignmentPreferenceKind Baseline {BaselineAlignmentPreferenceKind::First};
    OverflowPositionKind Overflow {OverflowPositionKind::None};
    LegacyPositionKind Legacy {LegacyPositionKind::None};
  };

  /// @brief Whether @p C is one of @p Cs.
  template <KeywordId C, KeywordId... Cs>
  constexpr inline bool IsAlignmentKeyword = ((C == Cs) || ...);

  /// @brief One of the keywords @p Cs and what goes with it, in a byte.
  template <KeywordId... Cs>
  struct PackedAlignment
  {
  private:
    constexpr static Array<KeywordId, sizeof...(Cs)> Keywords {Cs...};
    static_assert(sizeof...(Cs) <= 16uz);

    /// @brief An index into `Keywords`.
    uint8 _keyword : 4;
    /// @brief The kind that `ModifierOfAlignment` says goes with the keyword. 0 is the same as without one.
    uint8 _modifier : 2 {0};

  public:
    template <KeywordId C>
    requires IsAlignmentKeyword<C, Cs...>
    constexpr PackedAlignment(css::Keyword<C>) noexcept : _keyword {IndexOf(C)}
    {
    }

    template <KeywordId C>
    requires(IsAlignmentKeyword<C, Cs...> && ModifierOfAlignment(C) == AlignmentModifier::OverflowPosition)
    constexpr PackedAlignment(css::Keyword<C>, Maybe<specified::OverflowPosition> overflow) noexcept
        : _keyword {IndexOf(C)}, _modifier {static_cast<uint8>(ComputeKind(overflow))}
    {
    }

    constexpr PackedAlignment(keywords::Baseline, Maybe<BaselineAlignmentPreference> preference) noexcept
    requires IsAlignmentKeyword<KeywordId::Baseline, Cs...>
        : _keyword {IndexOf(KeywordId::Baseline)}, _modifier {static_cast<uint8>(ComputeKind(preference))}
    {
    }

    constexpr PackedAlignment(keywords::Legacy, Maybe<specified::LegacyPosition> position) noexcept
    requires IsAlignmentKeyword<KeywordId::Legacy, Cs...>
        : _keyword {IndexOf(KeywordId::Legacy)}, _modifier {static_cast<uint8>(ComputeKind(position))}
    {
    }

    KRYS_NODISCARD constexpr bool IsAuto() const noexcept
    requires IsAlignmentKeyword<KeywordId::Auto, Cs...>
    {
      return Keyword() == KeywordId::Auto;
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return Keyword() == KeywordId::Normal;
    }

    KRYS_NODISCARD constexpr bool IsStretch() const noexcept
    {
      return Keyword() == KeywordId::Stretch;
    }

    KRYS_NODISCARD constexpr bool IsCenter() const noexcept
    {
      return Keyword() == KeywordId::Center;
    }

    KRYS_NODISCARD constexpr bool IsAnchorCenter() const noexcept
    requires IsAlignmentKeyword<KeywordId::AnchorCenter, Cs...>
    {
      return Keyword() == KeywordId::AnchorCenter;
    }

    KRYS_NODISCARD constexpr bool IsBaseline() const noexcept
    requires IsAlignmentKeyword<KeywordId::Baseline, Cs...>
    {
      return Keyword() == KeywordId::Baseline;
    }

    KRYS_NODISCARD constexpr bool IsFirstBaseline() const noexcept
    requires IsAlignmentKeyword<KeywordId::Baseline, Cs...>
    {
      return IsBaseline() && Parts().Baseline == BaselineAlignmentPreferenceKind::First;
    }

    /// @brief Whether this is `legacy` without a position.
    KRYS_NODISCARD constexpr bool IsLegacyNone() const noexcept
    requires IsAlignmentKeyword<KeywordId::Legacy, Cs...>
    {
      return Keyword() == KeywordId::Legacy && Parts().Legacy == LegacyPositionKind::None;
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
    KRYS_NODISCARD consteval static uint8 IndexOf(KeywordId keyword) noexcept
    {
      uint8 index = 0;
      while (Keywords[index] != keyword)
      {
        ++index;
      }
      return index;
    }

    KRYS_NODISCARD constexpr KeywordId Keyword() const noexcept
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
        return VisitBaselineAlignmentPreference(css::Keyword<C> {}, Parts().Baseline, visitor);
      }
      else if constexpr (Modifier == AlignmentModifier::OverflowPosition)
      {
        return VisitOverflowPosition(css::Keyword<C> {}, Parts().Overflow, visitor);
      }
      else if constexpr (Modifier == AlignmentModifier::LegacyPosition)
      {
        return VisitLegacyPosition(css::Keyword<C> {}, Parts().Legacy, visitor);
      }
      else
      {
        return visitor(css::Keyword<C> {});
      }
    }
  };
}
