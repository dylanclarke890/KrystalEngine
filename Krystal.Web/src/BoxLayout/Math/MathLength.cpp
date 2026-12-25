/*
 * Copyright (C) 2009 Alex Milowski (alex@milowski.com). All rights reserved.
 * Copyright (C) 2012 David Barton (dbarton@mathscribe.com). All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/BoxLayout/Math/MathLength.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitRatios.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"

namespace krys::web
{
  LayoutUnit ToUserUnits(const MathMLElement::Length &length, const css::ComputedStyle &style,
                         LayoutUnit referenceValue) noexcept
  {
    using LengthType = MathMLElement::LengthType;

    switch (length.Type)
    {
      // Zoom for physical units needs to be accounted for.
      case LengthType::Cm:
        return LayoutUnit(style.UsedZoom() * length.Value
                          * static_cast<float>(css::pxPerInch / css::cmPerInch));
      case LengthType::In:
        return LayoutUnit(style.UsedZoom() * length.Value * static_cast<float>(css::pxPerInch));
      case LengthType::Mm:
        return LayoutUnit(style.UsedZoom() * length.Value
                          * static_cast<float>(css::pxPerInch / css::mmPerInch));
      case LengthType::Pc:
        return LayoutUnit(style.UsedZoom() * length.Value
                          * static_cast<float>(css::pxPerInch / css::picasPerInch));
      case LengthType::Pt:
        return LayoutUnit(style.UsedZoom() * length.Value
                          * static_cast<float>(css::pxPerInch / css::ptsPerInch));
      case LengthType::Px: return LayoutUnit(style.UsedZoom() * length.Value);

      // Zoom for logical units is accounted for either in the font info or referenceValue.
      case LengthType::Em: return LayoutUnit(length.Value * style.GetFontCascade().Size());
      case LengthType::Ex:
        return LayoutUnit(length.Value * style.MetricsOfPrimaryFont().XHeight.value_or(0) * style.UsedZoom());
      case LengthType::MathUnit:      return LayoutUnit(length.Value * style.GetFontCascade().Size() / 18);
      case LengthType::Percentage:    return LayoutUnit(referenceValue * length.Value / 100);
      case LengthType::UnitLess:      return LayoutUnit(referenceValue * length.Value);
      case LengthType::ParsingFailed: return referenceValue;
    }

    krys_unreachable();
  }
}
