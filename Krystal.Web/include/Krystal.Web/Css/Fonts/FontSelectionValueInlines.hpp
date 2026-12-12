/*
 * Copyright (C) 2017 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSelectionAlgorithm.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include <algorithm>

namespace krys::web
{
  KRYS_NODISCARD inline Maybe<FontSelectionValue> FontWeightValue(css::KeywordId value) noexcept
  {
    switch (value)
    {
      case css::KeywordId::Normal:  return NormalWeightValue();
      case css::KeywordId::Bold:
      case css::KeywordId::Bolder:  return BoldWeightValue();
      case css::KeywordId::Lighter: return LightWeightValue();
      default:                      return null;
    }
  }

  KRYS_NODISCARD inline Maybe<css::KeywordId> FontWidthKeyword(FontSelectionValue width) noexcept
  {
    if (width == UltraCondensedWidthValue())
    {
      return css::KeywordId::UltraCondensed;
    }
    if (width == ExtraCondensedWidthValue())
    {
      return css::KeywordId::ExtraCondensed;
    }
    if (width == CondensedWidthValue())
    {
      return css::KeywordId::Condensed;
    }
    if (width == SemiCondensedWidthValue())
    {
      return css::KeywordId::SemiCondensed;
    }
    if (width == NormalWidthValue())
    {
      return css::KeywordId::Normal;
    }
    if (width == SemiExpandedWidthValue())
    {
      return css::KeywordId::SemiExpanded;
    }
    if (width == ExpandedWidthValue())
    {
      return css::KeywordId::Expanded;
    }
    if (width == ExtraExpandedWidthValue())
    {
      return css::KeywordId::ExtraExpanded;
    }
    if (width == UltraExpandedWidthValue())
    {
      return css::KeywordId::UltraExpanded;
    }
    return null;
  }

  KRYS_NODISCARD inline Maybe<FontSelectionValue> FontWidthValue(css::KeywordId value) noexcept
  {
    switch (value)
    {
      case css::KeywordId::UltraCondensed: return UltraCondensedWidthValue();
      case css::KeywordId::ExtraCondensed: return ExtraCondensedWidthValue();
      case css::KeywordId::Condensed:      return CondensedWidthValue();
      case css::KeywordId::SemiCondensed:  return SemiCondensedWidthValue();
      case css::KeywordId::Normal:         return NormalWidthValue();
      case css::KeywordId::SemiExpanded:   return SemiExpandedWidthValue();
      case css::KeywordId::Expanded:       return ExpandedWidthValue();
      case css::KeywordId::ExtraExpanded:  return ExtraExpandedWidthValue();
      case css::KeywordId::UltraExpanded:  return UltraExpandedWidthValue();
      default:                             return null;
    }
  }

  KRYS_NODISCARD inline Maybe<css::KeywordId> FontStyleKeyword(Maybe<FontSelectionValue> style,
                                                               FontStyleAxis axis) noexcept
  {
    if (!style)
    {
      return css::KeywordId::Normal;
    }
    if (style.value() == ItalicValue())
    {
      return axis == FontStyleAxis::ital ? css::KeywordId::Italic : css::KeywordId::Oblique;
    }
    return null;
  }

  KRYS_NODISCARD inline FontSelectionValue NormalizedFontItalicValue(float inputValue) noexcept
  {
    return FontSelectionValue {std::clamp(inputValue, -90.0f, 90.0f)};
  }
}
