/*
 * Copyright (C) 2015 Igalia S.L. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/CSS/Align/Used/ContentDistribution.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentPosition.hpp"
#include "Krystal.Web/CSS/Align/Used/OverflowAlignment.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web
{
  enum class LogicalBoxAxis : uint8;
}

namespace krys::web::css::used
{
  /// @brief What a box's content is aligned in, which `left`, `right`, `flow-start` and `flow-end` are
  /// resolved against.
  struct ContentAlignmentContext
  {
    /// @brief The box's axis that its content is aligned in.
    LogicalBoxAxis ContainerAxis;
    WritingMode ContainerWritingMode;
    /// @brief Whether `flow-start` and `flow-end` are the axis's end and start: a flex container's main
    /// start and end when its direction is reversed, or its cross start and end with `wrap-reverse`.
    bool FlowReversed {false};
  };

  /// @brief The used position of the alignment @p keyword in @p context: `left` and `right` are resolved to
  /// `Start` or `End` by the physical edges (line-left and line-right in the inline axis), and `flow-start`
  /// and `flow-end` by the flow's start and end.
  KRYS_NODISCARD ContentPosition PositionInContext(KeywordId keyword,
                                                   const ContentAlignmentContext &context) noexcept;

  /// @brief How a box's content is aligned in one axis, as `align-content` or `justify-content` gives it: a
  /// position, a distribution of the free space, and what happens when it overflows.
  class ContentAlignment
  {
  public:
    constexpr ContentAlignment() noexcept = default;

    constexpr ContentAlignment(ContentPosition position,
                               ContentDistribution distribution = ContentDistribution::Default,
                               OverflowAlignment overflow = OverflowAlignment::Default) noexcept
        : _position(ToUnderlying(position)), _distribution(ToUnderlying(distribution)),
          _overflow(ToUnderlying(overflow))
    {
    }

    void SetPosition(ContentPosition position) noexcept
    {
      _position = ToUnderlying(position);
    }

    void SetDistribution(ContentDistribution distribution) noexcept
    {
      _distribution = ToUnderlying(distribution);
    }

    void SetOverflow(OverflowAlignment overflow) noexcept
    {
      _overflow = ToUnderlying(overflow);
    }

    KRYS_NODISCARD ContentPosition Position() const noexcept
    {
      return static_cast<ContentPosition>(_position);
    }

    KRYS_NODISCARD ContentDistribution Distribution() const noexcept
    {
      return static_cast<ContentDistribution>(_distribution);
    }

    KRYS_NODISCARD OverflowAlignment Overflow() const noexcept
    {
      return static_cast<OverflowAlignment>(_overflow);
    }

    KRYS_NODISCARD bool IsNormal() const noexcept
    {
      return ContentPosition::Normal == static_cast<ContentPosition>(_position)
             && ContentDistribution::Default == static_cast<ContentDistribution>(_distribution);
    }

    /// @brief Whether the content is put at the start, as `normal` and the distributions that fall back to
    /// start are.
    KRYS_NODISCARD bool IsStartward() const noexcept;

    /// @brief Whether the content is put at the end.
    KRYS_NODISCARD bool IsEndward() const noexcept;

    KRYS_NODISCARD bool IsCentered() const noexcept;

    KRYS_NODISCARD bool operator==(const ContentAlignment &) const noexcept = default;

  private:
    uint16 _position : 4 {0};     // ContentPosition
    uint16 _distribution : 3 {0}; // ContentDistribution
    uint16 _overflow : 2 {0};     // OverflowAlignment
  };
}
