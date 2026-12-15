/*
 * Copyright (C) 2007-2022 Apple Inc. All rights reserved.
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
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css
{
  /// @grammar <font-tech> = <font-features-tech> | <color-font-tech> | variations | palettes | incremental
  /// @see https://drafts.csswg.org/css-fonts-4/#font-tech-values
  enum class FontTechnology : uint8
  {
    ColorColrv0,
    ColorColrv1,
    ColorCbdt,
    ColorSbix,
    ColorSvg,
    FeaturesAat,
    FeaturesGraphite,
    FeaturesOpentype,
    Incremental,
    Palettes,
    Variations,
  };

  consteval auto EnumKeywords(FontTechnology) noexcept
  {
    return KeywordTable<FontTechnology>({
      {FontTechnology::ColorColrv0, KeywordId::ColorColrv0},
      {FontTechnology::ColorColrv1, KeywordId::ColorColrv1},
      {FontTechnology::ColorCbdt, KeywordId::ColorCbdt},
      {FontTechnology::ColorSbix, KeywordId::ColorSbix},
      {FontTechnology::ColorSvg, KeywordId::ColorSvg},
      {FontTechnology::FeaturesAat, KeywordId::FeaturesAat},
      {FontTechnology::FeaturesGraphite, KeywordId::FeaturesGraphite},
      {FontTechnology::FeaturesOpentype, KeywordId::FeaturesOpentype},
      {FontTechnology::Incremental, KeywordId::Incremental},
      {FontTechnology::Palettes, KeywordId::Palettes},
      {FontTechnology::Variations, KeywordId::Variations},
    });
  }
}
