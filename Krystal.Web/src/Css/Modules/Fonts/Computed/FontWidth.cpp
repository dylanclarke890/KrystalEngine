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

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontWidth.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontWidth
    CSSValueConversion<css::computed::FontWidth>::operator()(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    const auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return css::keywords::Normal {};
    }

    switch (auto valueID = primitiveValue->ValueId(); valueID)
    {
      case css::ValueId::Invalid:
        return ConvertCSSValueToStyle<css::computed::FontWidth::Percentage>(state, *primitiveValue);
      case css::ValueId::UltraCondensed: return css::keywords::UltraCondensed {};
      case css::ValueId::ExtraCondensed: return css::keywords::ExtraCondensed {};
      case css::ValueId::Condensed:      return css::keywords::Condensed {};
      case css::ValueId::SemiCondensed:  return css::keywords::SemiCondensed {};
      case css::ValueId::Normal:         return css::keywords::Normal {};
      case css::ValueId::SemiExpanded:   return css::keywords::SemiExpanded {};
      case css::ValueId::Expanded:       return css::keywords::Expanded {};
      case css::ValueId::ExtraExpanded:  return css::keywords::ExtraExpanded {};
      case css::ValueId::UltraExpanded:  return css::keywords::UltraExpanded {};
      default:
        if (css::parse_property::IsSystemFontShorthand(valueID))
        {
          return css::keywords::Normal {};
        }

        state.SetCurrentPropertyInvalidAtComputedValueTime();
        return css::keywords::Normal {};
    }
  }

  // MARK: Blending
  css::computed::FontWidth Blending<css::computed::FontWidth>::Blend(const css::computed::FontWidth &a,
                                                                     const css::computed::FontWidth &b,
                                                                     const BlendingContext &context) noexcept
  {
    return style::Blend(a.GetPercentage(), b.GetPercentage(), context);
  }
}
