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

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Web/Css/Align/Used/OverflowAlignment.hpp"
#include "Krystal.Web/Css/Align/Used/SelfPosition.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web
{
  class LayoutUnit;
  enum class LogicalBoxAxis : uint8;
}

namespace krys::web::css::used
{
  /// @brief What a box is aligned in, which `self-start`, `self-end`, `left`, `right`, `flow-start` and
  /// `flow-end` are resolved against.
  struct SelfAlignmentContext
  {
    /// @brief The alignment container's axis that the box is aligned in.
    LogicalBoxAxis ContainerAxis;
    WritingMode ContainerWritingMode;
    /// @brief The aligned box's.
    WritingMode SubjectWritingMode;
    /// @brief Whether `flow-start` and `flow-end` are the axis's end and start: a flex container's cross
    /// start and end with `wrap-reverse`.
    bool FlowReversed {false};
  };

  /// @brief The used position of the alignment @p keyword in @p context: `self-start` and `self-end` are
  /// resolved to `Start` or `End` by the box's own writing mode, `left` and `right` by the physical edges
  /// (line-left and line-right in the inline axis), and `flow-start` and `flow-end` by the flow's start and
  /// end.
  KRYS_NODISCARD SelfPosition PositionInContext(KeywordId keyword,
                                                const SelfAlignmentContext &context) noexcept;

  /// @brief The used value of `align-self`, `justify-self`, `align-items` or `justify-items`: a position
  /// and its overflow alignment.
  // https://drafts.csswg.org/css-align-3/#self-alignment
  class SelfAlignment
  {
  public:
    constexpr SelfAlignment() noexcept = default;

    constexpr SelfAlignment(SelfPosition position,
                            OverflowAlignment overflow = OverflowAlignment::Default) noexcept
        : _position(ToUnderlying(position)), _overflow(ToUnderlying(overflow))
    {
    }

    void SetPosition(SelfPosition position) noexcept
    {
      _position = ToUnderlying(position);
    }

    void SetOverflow(OverflowAlignment overflow) noexcept
    {
      _overflow = ToUnderlying(overflow);
    }

    KRYS_NODISCARD SelfPosition Position() const noexcept
    {
      return static_cast<SelfPosition>(_position);
    }

    KRYS_NODISCARD OverflowAlignment Overflow() const noexcept
    {
      return static_cast<OverflowAlignment>(_overflow);
    }

    KRYS_NODISCARD bool IsNormal() const noexcept
    {
      return Position() == SelfPosition::Normal;
    }

    /// @brief How far from the container's start edge a box with @p extraSpace left over is put. Normal is
    /// treated as start.
    KRYS_NODISCARD static LayoutUnit AdjustmentFromStartEdge(LayoutUnit extraSpace,
                                                             SelfPosition alignmentPosition,
                                                             const SelfAlignmentContext &context) noexcept;

    KRYS_NODISCARD bool operator==(const SelfAlignment &) const noexcept = default;

  private:
    uint8 _position : 4 {0};
    uint8 _overflow : 2 {0};
  };
}
