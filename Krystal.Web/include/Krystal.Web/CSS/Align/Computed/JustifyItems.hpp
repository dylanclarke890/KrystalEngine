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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/CSS/Align/Computed/Internals/AlignmentEncoding.hpp"
#include "Krystal.Web/CSS/Align/Computed/Types/BaselinePreference.hpp"
#include "Krystal.Web/CSS/Align/Computed/Types/LegacyPosition.hpp"
#include "Krystal.Web/CSS/Align/Computed/Types/OverflowPosition.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"

namespace krys::web::css::specified
{
  struct JustifyItems;
}

namespace krys::web::css::used
{
  class SelfAlignment;
  struct SelfAlignmentContext;
}

namespace krys::web::css::computed
{
  /// @brief The `justify-self` of a box's children whose own is `auto`. In a byte.
  /// @see https://drafts.csswg.org/css-align/#propdef-justify-items
  struct JustifyItems
  {
    /// @brief Which of the grammar's alternatives it is.
    enum class Kind : uint8
    {
      Positioned,
      Normal,
      Stretch,
      Baseline,
      Legacy,
    };

    friend consteval Kind MaxEnumValue(Kind) noexcept
    {
      return Kind::Legacy;
    }

    /// @brief What `<overflow-position>? [ <self-position> | left | right ]` positions by.
    enum class Position : uint8
    {
      Center,
      Start,
      End,
      SelfStart,
      SelfEnd,
      FlowStart,
      FlowEnd,
      Left,
      Right,
    };

    friend consteval Position MaxEnumValue(Position) noexcept
    {
      return Position::Right;
    }

    friend consteval auto EnumKeywords(Position) noexcept
    {
      return KeywordTable<Position>({
        {Position::Center, KeywordId::Center},
        {Position::Start, KeywordId::Start},
        {Position::End, KeywordId::End},
        {Position::SelfStart, KeywordId::SelfStart},
        {Position::SelfEnd, KeywordId::SelfEnd},
        {Position::FlowStart, KeywordId::FlowStart},
        {Position::FlowEnd, KeywordId::FlowEnd},
        {Position::Left, KeywordId::Left},
        {Position::Right, KeywordId::Right},
        // Legacy value aliases.
        {Position::FlowStart, KeywordId::FlexStart},
        {Position::FlowEnd, KeywordId::FlexEnd},
      });
    }

  private:
    using Encoding = detail::AlignmentEncoding<Kind, Position>;

    /// @brief The alternative, and the position if it's positioned (see `AlignmentEncoding`).
    uint8 _value : 4;
    /// @brief The overflow position if it's positioned, the `BaselinePreference` if it's a baseline or the
    /// `LegacyPosition` if it's `legacy`.
    uint8 _modifier : 2 {0};

  public:
    constexpr JustifyItems(keywords::Normal) noexcept : _value {Encoding::Encode(Kind::Normal)}
    {
    }

    constexpr JustifyItems(keywords::Stretch) noexcept : _value {Encoding::Encode(Kind::Stretch)}
    {
    }

    constexpr JustifyItems(keywords::Legacy) noexcept : _value {Encoding::Encode(Kind::Legacy)}
    {
    }

    constexpr JustifyItems(Position position, Maybe<OverflowPosition> overflow = null) noexcept
        : _value {Encoding::Encode(position)}, _modifier {detail::EncodeOptional(overflow)}
    {
    }

    template <KeywordId C>
    requires detail::IsKeywordOf<Position, C>
    constexpr JustifyItems(Keyword<C> position) noexcept : JustifyItems(FromKeyword<Position>(position))
    {
    }

    template <KeywordId C, KeywordId O>
    requires(detail::IsKeywordOf<Position, C> && detail::IsKeywordOf<OverflowPosition, O>)
    constexpr JustifyItems(Keyword<C> position, Keyword<O> overflow) noexcept
        : JustifyItems(FromKeyword<Position>(position), FromKeyword<OverflowPosition>(overflow))
    {
    }

    constexpr JustifyItems(keywords::Baseline,
                           BaselinePreference preference = BaselinePreference::First) noexcept
        : _value {Encoding::Encode(Kind::Baseline)}, _modifier {ToUnderlying(preference)}
    {
    }

    template <KeywordId P>
    requires detail::IsKeywordOf<BaselinePreference, P>
    constexpr JustifyItems(keywords::Baseline baseline, Keyword<P> preference) noexcept
        : JustifyItems(baseline, FromKeyword<BaselinePreference>(preference))
    {
    }

    constexpr JustifyItems(keywords::Legacy, LegacyPosition position) noexcept
        : _value {Encoding::Encode(Kind::Legacy)},
          _modifier {detail::EncodeOptional(Maybe<LegacyPosition> {position})}
    {
    }

    template <KeywordId P>
    requires detail::IsKeywordOf<LegacyPosition, P>
    constexpr JustifyItems(keywords::Legacy legacy, Keyword<P> position) noexcept
        : JustifyItems(legacy, FromKeyword<LegacyPosition>(position))
    {
    }

    /// @brief Which of the grammar's alternatives it is.
    KRYS_NODISCARD constexpr Kind Alternative() const noexcept
    {
      return Encoding::KindOf(_value);
    }

    /// @brief What it's positioned by, if it's positioned.
    KRYS_NODISCARD constexpr Maybe<Position> Positioned() const noexcept
    {
      return Encoding::PositionOf(_value);
    }

    /// @brief The overflow position, if it's positioned with one.
    KRYS_NODISCARD constexpr Maybe<OverflowPosition> Overflow() const noexcept
    {
      return Alternative() == Kind::Positioned ? detail::DecodeOptional<OverflowPosition>(_modifier) : null;
    }

    /// @brief The baseline it aligns by, if it's a baseline.
    KRYS_NODISCARD constexpr Maybe<BaselinePreference> Baseline() const noexcept
    {
      if (Alternative() != Kind::Baseline)
      {
        return null;
      }
      return static_cast<BaselinePreference>(_modifier);
    }

    /// @brief Where `legacy` aligns, if it's `legacy` with a position.
    KRYS_NODISCARD constexpr Maybe<LegacyPosition> Legacy() const noexcept
    {
      return Alternative() == Kind::Legacy ? detail::DecodeOptional<LegacyPosition>(_modifier) : null;
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return Alternative() == Kind::Normal;
    }

    KRYS_NODISCARD constexpr bool IsStretch() const noexcept
    {
      return Alternative() == Kind::Stretch;
    }

    /// @brief Whether it's used as `stretch`: it's `stretch`, or it's `normal` (or `legacy` on its own, which
    /// behaves as it) and @p normalIsStretch.
    KRYS_NODISCARD constexpr bool ResolvesToStretch(bool normalIsStretch) const noexcept
    {
      return IsStretch() || ((IsNormal() || IsLegacyNone()) && normalIsStretch);
    }

    KRYS_NODISCARD constexpr bool IsBaseline() const noexcept
    {
      return Alternative() == Kind::Baseline;
    }

    KRYS_NODISCARD constexpr bool IsFirstBaseline() const noexcept
    {
      return Baseline() == BaselinePreference::First;
    }

    /// @brief Whether it's `legacy` on its own, before `ResolveLegacy`.
    KRYS_NODISCARD constexpr bool IsLegacyNone() const noexcept
    {
      return Alternative() == Kind::Legacy && !Legacy();
    }

    /// @brief The computed value, given the parent's: `legacy` on its own (the initial value) is the parent's
    /// value if that's `legacy` with a position, and otherwise `normal`.
    /// @see https://drafts.csswg.org/css-align/#valdef-justify-items-legacy
    KRYS_NODISCARD constexpr JustifyItems ResolveLegacy(const JustifyItems &parent) const noexcept
    {
      if (!IsLegacyNone())
      {
        return *this;
      }
      return parent.Legacy() ? parent : JustifyItems {keywords::Normal {}};
    }

    KRYS_NODISCARD constexpr bool operator==(const JustifyItems &) const noexcept = default;
  };

  static_assert(sizeof(JustifyItems) == 1uz);

  KRYS_NODISCARD constexpr JustifyItems InitialJustifyItems() noexcept
  {
    return keywords::Legacy {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::JustifyItems>
  {
    KRYS_NODISCARD computed::JustifyItems operator()(const specified::JustifyItems &) noexcept;
  };

  template <>
  struct Serialise<computed::JustifyItems>
  {
    void operator()(StringBuilder &builder, const computed::JustifyItems &value) noexcept;
  };

  /// @brief The `justify-self` that `justify-items` gives the children whose own is `auto`. `legacy` on its
  /// own behaves as `normal`.
  template <>
  struct ToUsed<computed::JustifyItems, used::SelfAlignment>
  {
    /// @param normal What `normal` behaves as in the formatting context.
    /// @param context What `self-*`, `left`, `right` and `flow-*` are resolved to start or end in.
    KRYS_NODISCARD used::SelfAlignment operator()(const computed::JustifyItems &value,
                                                  used::SelfAlignment normal,
                                                  const used::SelfAlignmentContext &context) noexcept;
  };
}
