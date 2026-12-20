/*
 * Copyright (C) 2018-2019 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Web/SVG/Angle.hpp"
#include "Krystal.Web/SVG/Properties/PropertyTraits.hpp"
#include <utility>

namespace krys::web::svg
{
  /// @brief A `<marker>`'s `markerUnits`: what its size and content are measured in.
  /// @see https://svgwg.org/svg2-draft/painting.html#MarkerUnitsAttribute
  enum class MarkerUnits : uint8
  {
    /// @brief An invalid value, which the attribute's initial value stands in for.
    Unknown,
    /// @brief The user units of the element the marker is drawn on.
    UserSpaceOnUse,
    /// @brief Its stroke width.
    StrokeWidth,
  };

  consteval MarkerUnits MaxEnumValue(MarkerUnits) noexcept
  {
    return MarkerUnits::StrokeWidth;
  }

  /// @brief The kind of a `<marker>`'s `orient` value.
  /// @see https://svgwg.org/svg2-draft/painting.html#OrientAttribute
  enum class MarkerOrient : uint8
  {
    /// @brief An invalid value: the initial value, an angle of 0, stands in for it.
    Unknown,
    /// @brief Along the path's direction.
    Auto,
    /// @brief At an angle.
    Angle,
    /// @brief Along the path's direction, reversed at the start.
    AutoStartReverse,
  };

  consteval MarkerOrient MaxEnumValue(MarkerOrient) noexcept
  {
    return MarkerOrient::AutoStartReverse;
  }

  template <>
  struct PropertyTraits<MarkerUnits>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(MarkerUnits::StrokeWidth);
    }

    KRYS_NODISCARD static DOMString ToString(MarkerUnits value) noexcept
    {
      switch (value)
      {
        case MarkerUnits::Unknown:        return {};
        case MarkerUnits::UserSpaceOnUse: return u8"userSpaceOnUse";
        case MarkerUnits::StrokeWidth:    return u8"strokeWidth";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static MarkerUnits FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"userSpaceOnUse")
      {
        return MarkerUnits::UserSpaceOnUse;
      }
      if (value == u8"strokeWidth")
      {
        return MarkerUnits::StrokeWidth;
      }
      return MarkerUnits::Unknown;
    }
  };

  template <>
  struct PropertyTraits<MarkerOrient>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(MarkerOrient::AutoStartReverse);
    }

    /// @brief The keyword kinds; an angle or anything else is Unknown here.
    KRYS_NODISCARD static MarkerOrient FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"auto")
      {
        return MarkerOrient::Auto;
      }
      if (value == u8"auto-start-reverse")
      {
        return MarkerOrient::AutoStartReverse;
      }
      return MarkerOrient::Unknown;
    }

    KRYS_NODISCARD static DOMString ToString(MarkerOrient value) noexcept
    {
      switch (value)
      {
        case MarkerOrient::Auto:             return u8"auto";
        case MarkerOrient::AutoStartReverse: return u8"auto-start-reverse";
        case MarkerOrient::Unknown:
        case MarkerOrient::Angle:            return {};
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }
  };

  /// @brief An `orient` value, as its angle and its kind: the angle is 0 for a keyword or an invalid value.
  template <>
  struct PropertyTraits<std::pair<Angle, MarkerOrient>>
  {
    KRYS_NODISCARD static std::pair<Angle, MarkerOrient> FromString(SVGElement &element,
                                                                    DOMStringView value) noexcept
    {
      auto kind = PropertyTraits<MarkerOrient>::FromString(element, value);
      if (kind != MarkerOrient::Unknown)
      {
        return {Angle {}, kind};
      }
      if (auto angle = Angle::Parse(value))
      {
        return {*angle, MarkerOrient::Angle};
      }
      return {Angle {}, MarkerOrient::Unknown};
    }
  };
}
