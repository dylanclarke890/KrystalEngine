/*
 * Copyright (C) 2011 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#pragma once

#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"

namespace krys::web
{
  /// @brief The text of an element with `text-combine-upright: all`: in vertical typographic writing modes,
  /// it's drawn horizontally in the space of one character (1em), with narrower glyphs or compressed to fit.
  /// @see https://drafts.csswg.org/css-writing-modes/#text-combine-upright
  /// @brief How text that `text-combine-upright` sets upright in one em is drawn: the font it's drawn in
  /// (horizontal, perhaps a narrower width variant), its width, ascent and descent in it, and how much it's
  /// compressed horizontally to fit.
  /// @see https://drafts.csswg.org/css-writing-modes-4/#text-combine-upright
  struct CombinedText
  {
    FontCascadeDescription Description;
    float Width {0};
    float Ascent {0};
    float Descent {0};
    float HorizontalScale {1};
  };

  /// @brief How @p text, with @p style, is combined: in its font if it fits an em (with a margin), or else
  /// its half, third or quarter width variant, or else compressed to an em, as Chrome compresses it.
  KRYS_NODISCARD CombinedText CombineText(const css::ComputedStyle &style, utf8_stringview text) noexcept;

  /// @brief Where combined text @p combined starts, on its baseline, to be centred in the box whose rect is
  /// @p boxRect in the space vertical text is painted in, turned a quarter.
  KRYS_NODISCARD PointF CombinedTextOrigin(const CombinedText &combined, const RectF &boxRect) noexcept;

  class RenderCombineText final : public RenderText
  {
    KRYS_NON_COPY_MOVABLE(RenderCombineText);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderCombineText);

  private:
    UniquePtr<css::ComputedStyle> _combineFontStyle;
    float _combinedTextWidth {0};
    float _combinedTextAscent {0};
    float _combinedTextDescent {0};
    float _horizontalScale {1};
    bool _isCombined : 1 {false};
    bool _needsFontUpdate : 1 {false};

  public:
    RenderCombineText(web::Text &textNode, utf8_string text) noexcept;

    ~RenderCombineText() noexcept override;

    /// @brief Combines the text again if its font or text changed since it last did.
    void CombineTextIfNeeded() noexcept;

    /// @brief Where to draw the combined text so it's centred in @p boxRect, if it's combined.
    KRYS_NODISCARD Maybe<PointF> ComputeTextOrigin(const RectF &boxRect) const noexcept;

    KRYS_NODISCARD bool IsCombined() const noexcept
    {
      return _isCombined;
    }

    /// @brief How much the combined text is compressed horizontally to fit one em (1 if it isn't).
    KRYS_NODISCARD float HorizontalScale() const noexcept
    {
      return _horizontalScale;
    }

    /// @brief Combined text takes one em.
    KRYS_NODISCARD static float CombinedTextWidth(const FontCascade &font) noexcept
    {
      return font.Size();
    }

    KRYS_NODISCARD const FontCascade &OriginalFont() const noexcept
    {
      return Parent()->Style().GetFontCascade();
    }

    /// @brief The font the combined text is drawn with: horizontal, with narrower glyphs if they fit.
    KRYS_NODISCARD const FontCascade &TextCombineFont() const noexcept
    {
      return _combineFontStyle->GetFontCascade();
    }

    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return u8"RenderCombineText";
    }

    void StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept override;

  private:
    void SetRenderedText(utf8_string text) noexcept override;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderCombineText)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderCombineText();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
