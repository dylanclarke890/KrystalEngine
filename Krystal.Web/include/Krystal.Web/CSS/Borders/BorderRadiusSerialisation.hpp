/*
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  struct BorderRadius;
}

namespace krys::web::css::computed
{
  struct BorderRadius;
}

namespace krys::web::css::traits
{
  /// @brief Specified and computed radii, minimally: each axis as a quad, and the vertical one only when it
  /// differs.
  template <TupleLike T>
  requires SameAsAnyOf<T, specified::BorderRadius, computed::BorderRadius>
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, const TContext &...context) noexcept
    {
      // @grammar <'border-radius'> = <length-percentage [0,∞]>{1,4} [ / <length-percentage [0,∞]>{1,4} ]?
      const Tuple horizontal {value.TopLeft()->Width(), value.TopRight()->Width(),
                              value.BottomRight()->Width(), value.BottomLeft()->Width()};
      const Tuple vertical {value.TopLeft()->Height(), value.TopRight()->Height(),
                            value.BottomRight()->Height(), value.BottomLeft()->Height()};

      SerialiseOnTupleLikeCoalescing(builder, horizontal, u8" ", context...);
      if (horizontal != vertical)
      {
        builder.Append(u8" / ");
        SerialiseOnTupleLikeCoalescing(builder, vertical, u8" ", context...);
      }
    }
  };
}

namespace krys::web::css
{
  /// @brief Whether all the radii are `0px`, as they are when they aren't given.
  template <typename T>
  KRYS_NODISCARD bool HasDefaultRadii(const T &radii) noexcept
  {
    auto isDefault = [](const auto &corner)
    {
      using Radius = remove_cvref_t<decltype(corner->Width())>;
      return corner->Width() == Radius {0_css_px} && corner->Height() == Radius {0_css_px};
    };

    return isDefault(radii.TopLeft()) && isDefault(radii.TopRight()) && isDefault(radii.BottomRight())
           && isDefault(radii.BottomLeft());
  }

  /// @brief Appends a basic shape's ` round <'border-radius'>`, unless the radii are the default.
  template <typename T, typename... TContext>
  void SerialiseRound(StringBuilder &builder, const T &radii, const TContext &...context) noexcept
  {
    if (!HasDefaultRadii(radii))
    {
      builder.Append(u8" round ");
      Serialise(builder, radii, context...);
    }
  }
}
