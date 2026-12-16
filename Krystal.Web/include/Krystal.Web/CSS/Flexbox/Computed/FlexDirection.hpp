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
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief The direction a flex container's main axis runs in.
  /// @see https://drafts.csswg.org/css-flexbox-1/#propdef-flex-direction
  // CSS3 Flexbox Properties
  enum class FlexDirection : uint8
  {
    Row,
    RowReverse,
    Column,
    ColumnReverse,
  };

  consteval FlexDirection MaxEnumValue(FlexDirection) noexcept
  {
    return FlexDirection::ColumnReverse;
  }

  consteval auto EnumKeywords(FlexDirection) noexcept
  {
    return KeywordTable<FlexDirection>({
      {FlexDirection::Row, KeywordId::Row},
      {FlexDirection::RowReverse, KeywordId::RowReverse},
      {FlexDirection::Column, KeywordId::Column},
      {FlexDirection::ColumnReverse, KeywordId::ColumnReverse},
    });
  }

  /// @brief Whether @p direction lays items out in a column.
  KRYS_NODISCARD constexpr bool IsColumnDirection(FlexDirection direction) noexcept
  {
    return direction == FlexDirection::Column || direction == FlexDirection::ColumnReverse;
  }

  /// @brief Whether @p direction lays items out in a row.
  KRYS_NODISCARD constexpr bool IsRowDirection(FlexDirection direction) noexcept
  {
    return direction == FlexDirection::Row || direction == FlexDirection::RowReverse;
  }

  /// @brief Whether @p direction lays items out in reverse.
  KRYS_NODISCARD constexpr bool IsReverseDirection(FlexDirection direction) noexcept
  {
    return direction == FlexDirection::RowReverse || direction == FlexDirection::ColumnReverse;
  }

  KRYS_NODISCARD constexpr FlexDirection InitialFlexDirection() noexcept
  {
    return FlexDirection::Row;
  }
}
