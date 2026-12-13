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

#include "Krystal.Web/Css/Align/Used/AlignmentContext.hpp"
#include "Krystal.Web/Css/Align/Used/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Used/ContentPosition.hpp"
#include "Krystal.Web/Css/Align/Used/OverflowAlignment.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css::used
{
  /// @brief @p position as `Start` or `End` in @p context's axis if it's relative to something else: `left`
  /// and `right` to the physical edges (line-left and line-right in the inline axis), and `flow-start` and
  /// `flow-end` to the flow's start and end.
  KRYS_NODISCARD ContentPosition PositionInContext(ContentPosition position,
                                                   const ContentAlignmentContext &context) noexcept;

  class ContentAlignment
  {
  public:
    constexpr ContentAlignment() noexcept = default;

    // Style data for Content-Distribution properties: align-content, justify-content.
    // <content-distribution> || [ <overflow-position>? && <content-position> ]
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

    KRYS_NODISCARD bool IsStartward(Maybe<text::TextDirection> leftRightAxisDirection = null,
                                    bool isFlexReverse = false) const noexcept;

    KRYS_NODISCARD bool IsEndward(Maybe<text::TextDirection> leftRightAxisDirection = null,
                                  bool isFlexReverse = false) const noexcept;

    // leftRightAxisDirection is only needed for justify-content (invalid for align-content).
    // Pass null if neither the inline axis nor the physical left-right axis matches the justify-content axis
    // (e.g. in flexbox).
    KRYS_NODISCARD bool IsCentered() const noexcept;

    /// @brief This with its position resolved by `PositionInContext`.
    KRYS_NODISCARD ContentAlignment InContext(const ContentAlignmentContext &context) const noexcept
    {
      auto resolved = *this;
      resolved.SetPosition(PositionInContext(Position(), context));
      return resolved;
    }

    KRYS_NODISCARD bool operator==(const ContentAlignment &) const noexcept = default;

  private:
    uint16 _position : 4 {0};     // ContentPosition
    uint16 _distribution : 3 {0}; // ContentDistribution
    uint16 _overflow : 2 {0};     // OverflowAlignment
  };
}
