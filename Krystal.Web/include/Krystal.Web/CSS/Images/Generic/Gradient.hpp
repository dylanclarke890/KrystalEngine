/*
 * Copyright (C) 2008-2021 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Colour/AlphaPremultiplication.hpp"
#include "Krystal.Colour/ColourInterpolationMethod.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/CollectDependencies.hpp"

namespace krys::web::css
{
  /// @grammar <side-or-corner> = [ left | right ] || [ top | bottom ]
  /// @see https://drafts.csswg.org/css-images-4/#typedef-side-or-corner
  enum class HorizontalSide : bool
  {
    Left,
    Right,
  };

  consteval HorizontalSide MaxEnumValue(HorizontalSide) noexcept
  {
    return HorizontalSide::Right;
  }

  consteval auto EnumKeywords(HorizontalSide) noexcept
  {
    return KeywordTable<HorizontalSide>({
      {HorizontalSide::Left, KeywordId::Left},
      {HorizontalSide::Right, KeywordId::Right},
    });
  }

  enum class VerticalSide : bool
  {
    Top,
    Bottom,
  };

  consteval VerticalSide MaxEnumValue(VerticalSide) noexcept
  {
    return VerticalSide::Bottom;
  }

  consteval auto EnumKeywords(VerticalSide) noexcept
  {
    return KeywordTable<VerticalSide>({
      {VerticalSide::Top, KeywordId::Top},
      {VerticalSide::Bottom, KeywordId::Bottom},
    });
  }

  struct GradientColorInterpolationMethod
  {
    enum class Default : bool
    {
      SRGB,
      OKLab,
    };

    ColourInterpolationMethod Method;
    Default DefaultMethod;

    KRYS_NODISCARD static GradientColorInterpolationMethod
      LegacyMethod(krys::AlphaPremultiplication alphaPremultiplication) noexcept
    {
      return {{ColourInterpolationMethod::SRGB {}, alphaPremultiplication}, Default::SRGB};
    }

    KRYS_NODISCARD bool operator==(const GradientColorInterpolationMethod &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct CollectDependencies<GradientColorInterpolationMethod>
  {
    constexpr void operator()(ComputedStyleDependencies &, const GradientColorInterpolationMethod &) noexcept
    {
    }
  };
}
