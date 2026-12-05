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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief The box a background or mask layer is painted within or positioned against.
  // <bg-clip> = <visual-box> | border-area | text
  // https://drafts.csswg.org/css-backgrounds-4/#typedef-bg-clip
  enum class FillBox : uint8
  {
    BorderBox,
    PaddingBox,
    ContentBox,
    BorderArea,
    Text,
    NoClip,
  };

  consteval FillBox MaxEnumValue(FillBox) noexcept
  {
    return FillBox::NoClip;
  }

  KRYS_NODISCARD constexpr FillBox ClipMax(FillBox clipA, FillBox clipB) noexcept
  {
    if (clipA == FillBox::BorderBox || clipB == FillBox::BorderBox)
    {
      return FillBox::BorderBox;
    }
    if (clipA == FillBox::PaddingBox || clipB == FillBox::PaddingBox)
    {
      return FillBox::PaddingBox;
    }
    if (clipA == FillBox::ContentBox || clipB == FillBox::ContentBox)
    {
      return FillBox::ContentBox;
    }
    return FillBox::NoClip;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::FillBox e) noexcept
  {
    switch (e)
    {
      case css::computed::FillBox::BorderBox:  return css::ValueId::BorderBox;
      case css::computed::FillBox::PaddingBox: return css::ValueId::PaddingBox;
      case css::computed::FillBox::ContentBox: return css::ValueId::ContentBox;
      case css::computed::FillBox::BorderArea: return css::ValueId::BorderArea;
      case css::computed::FillBox::Text:       return css::ValueId::Text;
      case css::computed::FillBox::NoClip:     return css::ValueId::NoClip;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::FillBox FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Border:
      case css::ValueId::BorderBox:  return css::computed::FillBox::BorderBox;
      case css::ValueId::Padding:
      case css::ValueId::PaddingBox: return css::computed::FillBox::PaddingBox;
      case css::ValueId::Content:
      case css::ValueId::ContentBox: return css::computed::FillBox::ContentBox;
      case css::ValueId::BorderArea: return css::computed::FillBox::BorderArea;
      case css::ValueId::Text:       return css::computed::FillBox::Text;
      case css::ValueId::NoClip:     return css::computed::FillBox::NoClip;
      default:                       break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::FillBox::BorderBox;
  }
}
