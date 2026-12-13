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
#include "Krystal.Web/Css/Align/Computed/Internals/AlignmentEncoding.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/BaselinePreference.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/OverflowPosition.hpp"
#include "Krystal.Web/Css/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/ToUsed.hpp"

namespace krys::web::css::specified
{
  struct JustifySelf;
}

namespace krys::web::css::computed
{
  struct JustifyItems;

  /// @brief How a box is aligned in its container, in the inline axis. In a byte.
  // <'justify-self'> = auto | <overflow-position>? [ normal | <self-position> | left | right ]
  //                    | stretch | <baseline-position> | anchor-center
  // https://drafts.csswg.org/css-align/#propdef-justify-self
  // https://drafts.csswg.org/css-anchor-position-1/#valdef-justify-self-anchor-center
  struct JustifySelf
  {
    /// @brief Which of the grammar's alternatives it is.
    enum class Kind : uint8
    {
      Positioned,
      Auto,
      Stretch,
      Baseline,
      AnchorCenter,
    };

    friend consteval Kind MaxEnumValue(Kind) noexcept
    {
      return Kind::AnchorCenter;
    }

    /// @brief What `<overflow-position>? [ normal | <self-position> | left | right ]` positions by.
    enum class Position : uint8
    {
      Normal,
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
        {Position::Normal, KeywordId::Normal},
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
    /// @brief The overflow position if it's positioned or the `BaselinePreference` if it's a baseline.
    uint8 _modifier : 2 {0};

  public:
    constexpr JustifySelf(keywords::Auto) noexcept : _value {Encoding::Encode(Kind::Auto)}
    {
    }

    constexpr JustifySelf(keywords::Stretch) noexcept : _value {Encoding::Encode(Kind::Stretch)}
    {
    }

    constexpr JustifySelf(keywords::AnchorCenter) noexcept : _value {Encoding::Encode(Kind::AnchorCenter)}
    {
    }

    constexpr JustifySelf(Position position, Maybe<OverflowPosition> overflow = null) noexcept
        : _value {Encoding::Encode(position)}, _modifier {detail::EncodeOptional(overflow)}
    {
    }

    template <KeywordId C>
    requires detail::IsKeywordOf<Position, C>
    constexpr JustifySelf(Keyword<C> position) noexcept : JustifySelf(FromKeyword<Position>(position))
    {
    }

    template <KeywordId C, KeywordId O>
    requires(detail::IsKeywordOf<Position, C> && detail::IsKeywordOf<OverflowPosition, O>)
    constexpr JustifySelf(Keyword<C> position, Keyword<O> overflow) noexcept
        : JustifySelf(FromKeyword<Position>(position), FromKeyword<OverflowPosition>(overflow))
    {
    }

    constexpr JustifySelf(keywords::Baseline,
                          BaselinePreference preference = BaselinePreference::First) noexcept
        : _value {Encoding::Encode(Kind::Baseline)}, _modifier {ToUnderlying(preference)}
    {
    }

    template <KeywordId P>
    requires detail::IsKeywordOf<BaselinePreference, P>
    constexpr JustifySelf(keywords::Baseline baseline, Keyword<P> preference) noexcept
        : JustifySelf(baseline, FromKeyword<BaselinePreference>(preference))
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

    KRYS_NODISCARD constexpr bool IsAuto() const noexcept
    {
      return Alternative() == Kind::Auto;
    }

    KRYS_NODISCARD constexpr bool IsStretch() const noexcept
    {
      return Alternative() == Kind::Stretch;
    }

    KRYS_NODISCARD constexpr bool IsBaseline() const noexcept
    {
      return Alternative() == Kind::Baseline;
    }

    KRYS_NODISCARD constexpr bool IsFirstBaseline() const noexcept
    {
      return Baseline() == BaselinePreference::First;
    }

    KRYS_NODISCARD constexpr bool IsAnchorCenter() const noexcept
    {
      return Alternative() == Kind::AnchorCenter;
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return Positioned() == Position::Normal;
    }

    KRYS_NODISCARD constexpr bool operator==(const JustifySelf &) const noexcept = default;
  };

  static_assert(sizeof(JustifySelf) == 1uz);
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::JustifySelf>
  {
    KRYS_NODISCARD computed::JustifySelf operator()(const specified::JustifySelf &) noexcept;
  };

  template <>
  struct Serialise<computed::JustifySelf>
  {
    void operator()(StringBuilder &builder, const computed::JustifySelf &value) noexcept;
  };

  /// @brief The used `justify-self`: `auto` behaves as the parent's `justify-items`, and `normal` as the
  /// formatting context says.
  template <>
  struct ToUsed<computed::JustifySelf, used::SelfAlignment>
  {
    /// @param parentItems The parent box's `justify-items`.
    /// @param normal What `normal` behaves as in the formatting context.
    KRYS_NODISCARD used::SelfAlignment operator()(const computed::JustifySelf &value,
                                                  const computed::JustifyItems &parentItems,
                                                  used::SelfAlignment normal) noexcept;

    /// @brief For a box without a parent, or absolutely positioned, where `auto` behaves as `normal`.
    KRYS_NODISCARD used::SelfAlignment operator()(const computed::JustifySelf &value,
                                                  used::SelfAlignment normal) noexcept;

    /// @brief With `self-*`, `left`, `right` and `flow-*` resolved to start or end in @p context.
    KRYS_NODISCARD used::SelfAlignment operator()(const computed::JustifySelf &value,
                                                  const computed::JustifyItems &parentItems,
                                                  used::SelfAlignment normal,
                                                  const used::SelfAlignmentContext &context) noexcept
    {
      return (*this)(value, parentItems, normal).InContext(context);
    }

    KRYS_NODISCARD used::SelfAlignment operator()(const computed::JustifySelf &value,
                                                  used::SelfAlignment normal,
                                                  const used::SelfAlignmentContext &context) noexcept
    {
      return (*this)(value, normal).InContext(context);
    }
  };
}
