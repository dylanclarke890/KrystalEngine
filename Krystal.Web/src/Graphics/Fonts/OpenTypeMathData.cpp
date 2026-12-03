/*
 * Copyright (C) 2014 Frederic Wang (fred.wang@free.fr). All rights reserved.
 * Copyright (C) 2016 Igalia S.L. All rights reserved.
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

#include "Krystal.Web/Graphics/Fonts/OpenTypeMathData.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Fonts/FontInstance.hpp"
#include <array>
#include <hb-ot.h>
#include <hb.h>

namespace krys::web
{
  static_assert(static_cast<int>(OpenTypeMathData::MathConstant::ScriptPercentScaleDown)
                == HB_OT_MATH_CONSTANT_SCRIPT_PERCENT_SCALE_DOWN);
  static_assert(static_cast<int>(OpenTypeMathData::MathConstant::FractionRuleThickness)
                == HB_OT_MATH_CONSTANT_FRACTION_RULE_THICKNESS);
  static_assert(static_cast<int>(OpenTypeMathData::MathConstant::RadicalDegreeBottomRaisePercent)
                == HB_OT_MATH_CONSTANT_RADICAL_DEGREE_BOTTOM_RAISE_PERCENT);

  /// @brief A HarfBuzz font in @p instance's face units (at its variations) for reading its MATH table, or
  /// null if the face has none.
  KRYS_NODISCARD static text::HbUniquePtr<hb_font_t> MathFontFor(const FontInstance &instance) noexcept
  {
    auto *face = instance.Face ? instance.Face->HarfBuzzFace() : nullptr;
    if (!face || !hb_ot_math_has_data(face))
    {
      return nullptr;
    }
    text::HbUniquePtr<hb_font_t> font(hb_font_create(face));
    instance.Face->ApplyVariations(font.get());
    return font;
  }

  OpenTypeMathData::OpenTypeMathData(const FontInstance &font) noexcept : _mathFont(MathFontFor(font))
  {
  }

  OpenTypeMathData::~OpenTypeMathData() noexcept = default;

  float OpenTypeMathData::GetMathConstant(const Font &font, MathConstant constant) const noexcept
  {
    hb_position_t value =
      hb_ot_math_get_constant(_mathFont.get(), static_cast<hb_ot_math_constant_t>(constant));
    if (constant == MathConstant::ScriptPercentScaleDown
        || constant == MathConstant::ScriptScriptPercentScaleDown
        || constant == MathConstant::RadicalDegreeBottomRaisePercent)
    {
      return static_cast<float>(value / 100.0);
    }

    return static_cast<float>(value) * font.SizePerUnit();
  }

  float OpenTypeMathData::GetItalicCorrection(const Font &font, text::Glyph glyph) const noexcept
  {
    return static_cast<float>(hb_ot_math_get_glyph_italics_correction(_mathFont.get(), glyph))
           * font.SizePerUnit();
  }

  void OpenTypeMathData::GetMathVariants(text::Glyph glyph, bool isVertical, List<text::Glyph> &sizeVariants,
                                         List<AssemblyPart> &assemblyParts) const noexcept
  {
    hb_direction_t direction = isVertical ? HB_DIRECTION_BTT : HB_DIRECTION_LTR;

    sizeVariants.clear();
    std::array<hb_ot_math_glyph_variant_t, 10> variants {};
    uint32 variantsSize = static_cast<uint32>(variants.size());
    uint32 count;
    uint32 offset = 0;
    do
    {
      count = variantsSize;
      hb_ot_math_get_glyph_variants(_mathFont.get(), glyph, direction, offset, &count, variants.data());
      offset += count;
      for (uint32 i = 0; i < count; i++)
      {
        sizeVariants.push_back(static_cast<text::Glyph>(variants[i].glyph));
      }
    } while (count == variantsSize);

    assemblyParts.clear();
    std::array<hb_ot_math_glyph_part_t, 10> parts {};
    uint32 partsSize = static_cast<uint32>(parts.size());
    offset = 0;
    do
    {
      count = partsSize;
      hb_ot_math_get_glyph_assembly(_mathFont.get(), glyph, direction, offset, &count, parts.data(), nullptr);
      offset += count;
      for (uint32 i = 0; i < count; i++)
      {
        assemblyParts.push_back(
          AssemblyPart {.Glyph = static_cast<text::Glyph>(parts[i].glyph),
                        .IsExtender = (parts[i].flags & HB_OT_MATH_GLYPH_PART_FLAG_EXTENDER) != 0});
      }
    } while (count == partsSize);
  }
}
