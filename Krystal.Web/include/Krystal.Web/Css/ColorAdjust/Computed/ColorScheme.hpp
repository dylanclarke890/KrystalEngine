/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  struct ColorScheme;
}

namespace krys::web::css::computed
{
  /// @brief A colour scheme an element can be drawn in.
  enum class ColorSchemeValue : uint8
  {
    Light,
    Dark,
  };

  consteval ColorSchemeValue MaxEnumValue(ColorSchemeValue) noexcept
  {
    return ColorSchemeValue::Dark;
  }

  /// @brief A computed `color-scheme`.
  struct ColorScheme
  {
    SpaceSeparated<SmallList<CustomIdentifier, 0>> Schemes;
    Maybe<keywords::Only> Only;

    ColorScheme(keywords::Normal) noexcept : Only {null}
    {
    }

    ColorScheme(SpaceSeparated<SmallList<CustomIdentifier, 0>> &&schemes, Maybe<keywords::Only> only) noexcept
        : Schemes {krys::move(schemes)}, Only {only}
    {
    }

    // As an optimization, if `schemes` is empty, that indicates the
    // entire value should be considered `normal`.
    KRYS_NODISCARD bool IsNormal() const noexcept
    {
      return Schemes.empty();
    }

    KRYS_NODISCARD EnumSet<ColorSchemeValue> GetColorScheme() const noexcept;

    KRYS_NODISCARD bool operator==(const ColorScheme &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ColorScheme &colorScheme) noexcept
  {
    if constexpr (!I)
    {
      return colorScheme.Schemes;
    }
    else if constexpr (I == 1)
    {
      return colorScheme.Only;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::ColorScheme>
  {
    void operator()(StringBuilder &, const computed::ColorScheme &) noexcept;
  };

  template <>
  struct ToComputed<computed::ColorScheme>
  {
    KRYS_NODISCARD computed::ColorScheme operator()(const specified::ColorScheme &,
                                                    const StyleBuilderState &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::ColorScheme, 2)
