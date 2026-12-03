/*
 * Copyright (C) 2024 Igalia S.L.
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

#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Text/FreeTypeFace.hpp"
#include "Krystal.Text/HarfBuzz.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCascade.hpp"
#include <algorithm>
#include <cmath>
#include <freetype/freetype.h>
#include <hb.h>
#include <limits>

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD hb_position_t FloatToHarfBuzzPosition(float value) noexcept
    {
      constexpr static float HbPosition = 1 << 16;
      return static_cast<hb_position_t>(std::clamp<double>(std::round(value * HbPosition),
                                                           std::numeric_limits<hb_position_t>::min(),
                                                           std::numeric_limits<hb_position_t>::max()));
    }

    /// @brief The glyph of @p unicode (with @p variation) in @p font's parent, which reads the face's tables.
    KRYS_NODISCARD Maybe<hb_codepoint_t> GlyphFor(hb_font_t *font, const Font &context,
                                                  hb_codepoint_t unicode,
                                                  Maybe<hb_codepoint_t> variation) noexcept
    {
      if (FontCascade::TreatAsSpace(unicode))
      {
        unicode = text::Space;
      }
      else if (FontCascade::TreatAsZeroWidthSpaceInComplexScript(unicode))
      {
        unicode = text::ZeroWidthSpace;
      }

      auto *parent = hb_font_get_parent(font);
      hb_codepoint_t returnValue;
      if (hb_font_get_glyph(parent, unicode, variation.value_or(0), &returnValue))
      {
        return returnValue;
      }

      if (!variation)
      {
        return null;
      }

      // If we failed to get a glyph with a variation, try to get a glyph without
      // the variation unless emoji is requested and font doesn't support colors
      // or text is requested and it's a color font.
      // FIXME: it would be better to check if the font has a color/text glyph for the given codepoint.
      bool isColorBitmapFont = context.PlatformData().IsColorBitmapFont();
      if (*variation == text::EmojiVariationSelector && !isColorBitmapFont)
      {
        return null;
      }

      if (*variation == text::TextVariationSelector && isColorBitmapFont)
      {
        return null;
      }

      if (hb_font_get_glyph(parent, unicode, 0, &returnValue))
      {
        return returnValue;
      }
      return null;
    }

    KRYS_NODISCARD hb_font_funcs_t *HarfBuzzFontFunctions() noexcept
    {
      static hb_font_funcs_t *fontFunctions = []
      {
        auto *functions = hb_font_funcs_create();

        hb_font_funcs_set_nominal_glyph_func(
          functions,
          [](hb_font_t *font, void *context, hb_codepoint_t unicode, hb_codepoint_t *glyph,
             void *) -> hb_bool_t
          {
            auto hbGlyph = GlyphFor(font, *static_cast<const Font *>(context), unicode, null);
            if (!hbGlyph)
            {
              return false;
            }
            *glyph = *hbGlyph;
            return true;
          },
          nullptr, nullptr);

        hb_font_funcs_set_variation_glyph_func(
          functions,
          [](hb_font_t *font, void *context, hb_codepoint_t unicode, hb_codepoint_t variation,
             hb_codepoint_t *glyph, void *) -> hb_bool_t
          {
            auto hbGlyph = GlyphFor(font, *static_cast<const Font *>(context), unicode, variation);
            if (!hbGlyph)
            {
              return false;
            }
            *glyph = *hbGlyph;
            return true;
          },
          nullptr, nullptr);

        // Advances and extents come from the font, so shaped text measures as the simple path does.
        hb_font_funcs_set_glyph_h_advance_func(
          functions,
          [](hb_font_t *, void *context, hb_codepoint_t glyph, void *) -> hb_position_t
          {
            auto &font = *static_cast<const Font *>(context);
            return FloatToHarfBuzzPosition(
              font.WidthForGlyph(static_cast<text::Glyph>(glyph), Font::SyntheticBoldInclusion::Exclude));
          },
          nullptr, nullptr);

        hb_font_funcs_set_glyph_extents_func(
          functions,
          [](hb_font_t *, void *context, hb_codepoint_t glyph, hb_glyph_extents_t *extents,
             void *) -> hb_bool_t
          {
            auto &font = *static_cast<const Font *>(context);
            auto bounds = font.BoundsForGlyph(static_cast<text::Glyph>(glyph));
            extents->x_bearing = FloatToHarfBuzzPosition(bounds.X());
            extents->y_bearing = FloatToHarfBuzzPosition(-bounds.Y());
            extents->width = FloatToHarfBuzzPosition(bounds.Width());
            extents->height = FloatToHarfBuzzPosition(-bounds.Height());
            return true;
          },
          nullptr, nullptr);

        hb_font_funcs_make_immutable(functions);
        return functions;
      }();
      return fontFunctions;
    }
  }

  hb_font_t *Font::HarfBuzzFont() const noexcept
  {
    if (_harfBuzzFont)
    {
      return _harfBuzzFont.get();
    }

    auto *face = PlatformData().Face();
    if (!face)
    {
      return nullptr;
    }

    auto *hbFace = face->HarfBuzzFace();
    if (!hbFace || hb_face_get_glyph_count(hbFace) == 0)
    {
      return nullptr;
    }

    text::HbUniquePtr<hb_font_t> parent(hb_font_create(hbFace));
    face->ApplyVariations(parent.get());

    // Create a subfont with custom functions so that the missing ones are taken from the parent.
    _harfBuzzFont.reset(hb_font_create_sub_font(parent.get()));
    hb_font_set_funcs(_harfBuzzFont.get(), HarfBuzzFontFunctions(), const_cast<Font *>(this), nullptr);

    float size = PlatformData().Size();
    auto scale = FloatToHarfBuzzPosition(size);
    hb_font_set_scale(_harfBuzzFont.get(), scale, scale);
    hb_font_set_ptem(_harfBuzzFont.get(), size);
    hb_font_make_immutable(_harfBuzzFont.get());
    return _harfBuzzFont.get();
  }
}
