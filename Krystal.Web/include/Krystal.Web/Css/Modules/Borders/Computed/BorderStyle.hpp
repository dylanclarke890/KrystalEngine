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

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief A `<line-style>`, as `border-style` and the other line-style properties take it.
  // <line-style> = none | hidden | dotted | dashed | solid | double | groove | ridge | inset | outset
  // https://drafts.csswg.org/css-borders-4/#typedef-line-style
  // The enumerators are in order of their precedence for border-collapsing, and css-value-keywords.in lists
  // the keywords in the same order: don't reorder them.
  enum class BorderStyle : uint8
  {
    None,
    Hidden,
    Inset,
    Groove,
    Outset,
    Ridge,
    Dotted,
    Dashed,
    Solid,
    Double,
  };

  consteval BorderStyle MaxEnumValue(BorderStyle) noexcept
  {
    return BorderStyle::Double;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::BorderStyle e) noexcept
  {
    switch (e)
    {
      case css::computed::BorderStyle::None:   return css::ValueId::None;
      case css::computed::BorderStyle::Hidden: return css::ValueId::Hidden;
      case css::computed::BorderStyle::Inset:  return css::ValueId::Inset;
      case css::computed::BorderStyle::Groove: return css::ValueId::Groove;
      case css::computed::BorderStyle::Ridge:  return css::ValueId::Ridge;
      case css::computed::BorderStyle::Outset: return css::ValueId::Outset;
      case css::computed::BorderStyle::Dotted: return css::ValueId::Dotted;
      case css::computed::BorderStyle::Dashed: return css::ValueId::Dashed;
      case css::computed::BorderStyle::Solid:  return css::ValueId::Solid;
      case css::computed::BorderStyle::Double: return css::ValueId::Double;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::BorderStyle FromValueId(css::ValueId valueID) noexcept
  {
    return static_cast<css::computed::BorderStyle>(static_cast<uint16>(valueID)
                                                   - static_cast<uint16>(css::ValueId::None));
  }

#define KRYS_MAPPING_TYPE OutlineStyle
#define KRYS_MAPPING_FOR_EACH(CASE)                                                                          \
  CASE(Auto)                                                                                                 \
  CASE(None)                                                                                                 \
  CASE(Inset) CASE(Groove) CASE(Ridge) CASE(Outset) CASE(Dotted) CASE(Dashed) CASE(Solid) CASE(Double)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH

  KRYS_NODISCARD constexpr css::ValueId ToValueId(CompositeOperator e) noexcept
  {
    switch (e)
    {
      case CompositeOperator::SourceOver: return css::ValueId::Add;
      case CompositeOperator::SourceIn:   return css::ValueId::Intersect;
      case CompositeOperator::SourceOut:  return css::ValueId::Subtract;
      case CompositeOperator::Xor:        return css::ValueId::Exclude;
      default:                            break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }
}
