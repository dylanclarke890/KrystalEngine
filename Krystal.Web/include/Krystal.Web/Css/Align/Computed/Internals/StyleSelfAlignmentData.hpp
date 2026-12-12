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
#include "Krystal.Web/Css/Align/Used/ItemPosition.hpp"
#include "Krystal.Web/Css/Align/Used/OverflowAlignment.hpp"

namespace krys::web
{
  class LayoutUnit;
  class WritingMode;

  enum class LogicalBoxAxis : uint8;

  class StyleSelfAlignmentData
  {
  public:
    constexpr StyleSelfAlignmentData() noexcept = default;

    // Style data for Self-Alignment and Default-Alignment properties: align-{self, items}, justify-{self,
    // items}. [ <self-position> && <overflow-position>? ] | [ legacy && [ left | right | center ] ]
    constexpr StyleSelfAlignmentData(
      css::used::ItemPosition position,
      css::used::OverflowAlignment overflow = css::used::OverflowAlignment::Default,
      css::used::ItemPositionType positionType = css::used::ItemPositionType::NonLegacy) noexcept
        : _position(ToUnderlying(position)), _positionType(ToUnderlying(positionType)),
          _overflow(ToUnderlying(overflow))
    {
    }

    void SetPosition(css::used::ItemPosition position) noexcept
    {
      _position = ToUnderlying(position);
    }

    void SetPositionType(css::used::ItemPositionType positionType) noexcept
    {
      _positionType = ToUnderlying(positionType);
    }

    void SetOverflow(css::used::OverflowAlignment overflow) noexcept
    {
      _overflow = ToUnderlying(overflow);
    }

    KRYS_NODISCARD css::used::ItemPosition Position() const noexcept
    {
      return static_cast<css::used::ItemPosition>(_position);
    }

    KRYS_NODISCARD css::used::ItemPositionType PositionType() const noexcept
    {
      return static_cast<css::used::ItemPositionType>(_positionType);
    }

    KRYS_NODISCARD css::used::OverflowAlignment Overflow() const noexcept
    {
      return static_cast<css::used::OverflowAlignment>(_overflow);
    }

    KRYS_NODISCARD bool
      IsNormal(css::used::ItemPosition autoAlignment = css::used::ItemPosition::Normal) const noexcept
    {
      if (Position() == css::used::ItemPosition::Auto)
      {
        return autoAlignment == css::used::ItemPosition::Normal;
      }
      return Position() == css::used::ItemPosition::Normal;
    }

    // Must resolve Auto before calling. Normal treated as Start.
    // Returns position adjustment from container's start edge.
    KRYS_NODISCARD static LayoutUnit AdjustmentFromStartEdge(LayoutUnit extraSpace,
                                                             css::used::ItemPosition alignmentPosition,
                                                             LogicalBoxAxis containerAxis,
                                                             WritingMode containerWritingMode,
                                                             WritingMode selfWritingMode) noexcept;

    KRYS_NODISCARD bool operator==(const StyleSelfAlignmentData &) const noexcept = default;

  private:
    uint8 _position : 4 {0};
    uint8 _positionType : 1 {0}; // Whether or not alignment uses the 'legacy' keyword.
    uint8 _overflow : 2 {0};
  };
}
