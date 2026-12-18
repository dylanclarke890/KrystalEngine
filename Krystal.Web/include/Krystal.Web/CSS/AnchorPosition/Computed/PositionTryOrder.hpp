/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-anchor-position-1/#position-try-order-property
  enum class PositionTryOrder : uint8
  {
    Normal,
    MostWidth,
    MostHeight,
    MostBlockSize,
    MostInlineSize,
  };

  consteval PositionTryOrder MaxEnumValue(PositionTryOrder) noexcept
  {
    return PositionTryOrder::MostInlineSize;
  }

  consteval auto EnumKeywords(PositionTryOrder) noexcept
  {
    return KeywordTable<PositionTryOrder>({
      {PositionTryOrder::Normal, KeywordId::Normal},
      {PositionTryOrder::MostWidth, KeywordId::MostWidth},
      {PositionTryOrder::MostHeight, KeywordId::MostHeight},
      {PositionTryOrder::MostBlockSize, KeywordId::MostBlockSize},
      {PositionTryOrder::MostInlineSize, KeywordId::MostInlineSize},
    });
  }

  KRYS_NODISCARD constexpr PositionTryOrder InitialPositionTryOrder() noexcept
  {
    return PositionTryOrder::Normal;
  }
}

namespace krys::web::css
{
  KRYS_NODISCARD LogicalBoxAxis BoxAxisForPositionTryOrder(computed::PositionTryOrder, WritingMode) noexcept;
}
