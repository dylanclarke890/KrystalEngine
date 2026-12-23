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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief The box a background or mask layer is painted within or positioned against.
  /// @see https://drafts.csswg.org/css-backgrounds-4/#typedef-bg-clip
  /// @see https://drafts.csswg.org/css-masking-1/#the-mask-clip
  enum class FillBox : uint8
  {
    BorderBox,
    PaddingBox,
    ContentBox,
    /// @brief `fill-box`, which only a mask layer can have, as `stroke-box` and `view-box`.
    FillBox,
    StrokeBox,
    ViewBox,
    BorderArea,
    Text,
    /// @brief `border-area text`: the union of the two. It has no single keyword, so it's left out of the
    /// keywords and serialised by hand.
    BorderAreaText,
    NoClip,
  };

  consteval FillBox MaxEnumValue(FillBox) noexcept
  {
    return FillBox::NoClip;
  }

  consteval auto EnumKeywords(FillBox) noexcept
  {
    return KeywordTable<FillBox>({
      {FillBox::BorderBox, KeywordId::BorderBox},
      {FillBox::PaddingBox, KeywordId::PaddingBox},
      {FillBox::ContentBox, KeywordId::ContentBox},
      {FillBox::FillBox, KeywordId::FillBox},
      {FillBox::StrokeBox, KeywordId::StrokeBox},
      {FillBox::ViewBox, KeywordId::ViewBox},
      {FillBox::BorderArea, KeywordId::BorderArea},
      {FillBox::Text, KeywordId::Text},
      {FillBox::NoClip, KeywordId::NoClip},
    });
  }
}

namespace krys::web::css::computed
{
  /// @brief Whether @p box clips to the element's text, alone or with its border area.
  KRYS_NODISCARD constexpr bool ClipsToText(FillBox box) noexcept
  {
    return box == FillBox::Text || box == FillBox::BorderAreaText;
  }

  /// @brief What @p box is of a box that isn't an SVG element's: `fill-box` its content box, `stroke-box` and
  /// `view-box` its border box, and the others themselves.
  /// @see https://drafts.csswg.org/css-box-4/#typedef-coord-box
  KRYS_NODISCARD constexpr FillBox ToVisualBox(FillBox box) noexcept
  {
    switch (box)
    {
      case FillBox::FillBox:   return FillBox::ContentBox;
      case FillBox::StrokeBox:
      case FillBox::ViewBox:   return FillBox::BorderBox;
      default:                 return box;
    }
  }
}

namespace krys::web::css::specified
{
  struct BorderAreaOrText;
}

namespace krys::web::css::traits
{
  /// @brief As its keywords, and `border-area || text` as one of them.
  template <>
  struct ToComputed<computed::FillBox> : css::detail::ToComputedEnum<computed::FillBox>
  {
    using ToComputedEnum::operator();

    KRYS_NODISCARD computed::FillBox operator()(const specified::BorderAreaOrText &value) noexcept;
  };

  /// @brief As its keyword, and `border-area text` as both.
  template <>
  struct Serialise<computed::FillBox>
  {
    void operator()(StringBuilder &builder, computed::FillBox value) noexcept;
  };
}
