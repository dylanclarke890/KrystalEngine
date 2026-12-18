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
  /// @brief Which of a box's edges block-step rounding adds its extra space to.
  /// @see https://drafts.csswg.org/css-rhythm-1/#propdef-block-step-insert
  enum class BlockStepInsert : uint8
  {
    MarginBox,
    PaddingBox,
    ContentBox,
  };

  consteval BlockStepInsert MaxEnumValue(BlockStepInsert) noexcept
  {
    return BlockStepInsert::ContentBox;
  }

  consteval auto EnumKeywords(BlockStepInsert) noexcept
  {
    return KeywordTable<BlockStepInsert>({
      {BlockStepInsert::MarginBox, KeywordId::MarginBox},
      {BlockStepInsert::PaddingBox, KeywordId::PaddingBox},
      {BlockStepInsert::ContentBox, KeywordId::ContentBox},
    });
  }

  KRYS_NODISCARD constexpr BlockStepInsert InitialBlockStepInsert() noexcept
  {
    return BlockStepInsert::MarginBox;
  }
}
