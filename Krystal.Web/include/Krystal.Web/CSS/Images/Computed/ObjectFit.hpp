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
  /// @brief How a replaced element's content is sized to fit its box.
  /// @see https://drafts.csswg.org/css-images-3/#propdef-object-fit
  enum class ObjectFit : uint8
  {
    Fill,
    Contain,
    Cover,
    None,
    ScaleDown,
  };

  consteval ObjectFit MaxEnumValue(ObjectFit) noexcept
  {
    return ObjectFit::ScaleDown;
  }

  consteval auto EnumKeywords(ObjectFit) noexcept
  {
    return KeywordTable<ObjectFit>({
      {ObjectFit::Fill, KeywordId::Fill},
      {ObjectFit::Contain, KeywordId::Contain},
      {ObjectFit::Cover, KeywordId::Cover},
      {ObjectFit::None, KeywordId::None},
      {ObjectFit::ScaleDown, KeywordId::ScaleDown},
    });
  }

  KRYS_NODISCARD constexpr ObjectFit InitialObjectFit() noexcept
  {
    return ObjectFit::Fill;
  }
}
