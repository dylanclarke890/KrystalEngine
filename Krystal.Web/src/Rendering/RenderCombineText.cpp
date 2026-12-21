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

#include "Krystal.Web/Rendering/RenderCombineText.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSelector.hpp"

namespace krys::web
{
  namespace
  {
    // Allow an em and a 15% margin.
    constexpr float TextCombineMargin = 1.15f;
  }

  CombinedText CombineText(const css::ComputedStyle &style, utf8_stringview text) noexcept
  {
    auto description = style.GetFontCascade().GetFontDescription();
    float emWidth = description.ComputedSize * TextCombineMargin;
    auto fontSelector = ShareRefPtr(style.GetFontCascade().GetFontSelector());

    // The combined text is drawn horizontally.
    description.Orientation = FontOrientation::Horizontal;

    auto widthWith = [&](const FontCascadeDescription &fontDescription, GlyphOverflow &glyphOverflow)
    {
      FontCascade font(FontCascadeDescription {fontDescription}, style.GetFontCascade());
      font.Update(RefPtr {fontSelector});
      glyphOverflow = GlyphOverflow {.ComputeBounds = true};
      auto run = TextRun {.Text = text, .CharacterScanForCodePath = true};
      return font.Width(run, nullptr, &glyphOverflow);
    };

    auto combined = CombinedText {};
    GlyphOverflow glyphOverflow;
    auto width = widthWith(description, glyphOverflow);
    auto fits = width <= emWidth;
    if (!fits)
    {
      // Try the compressed glyphs of the half, third and quarter width variants.
      auto variantDescription = description;
      constexpr Array<FontWidthVariant, 3> widthVariants {
        FontWidthVariant::HalfWidth, FontWidthVariant::ThirdWidth, FontWidthVariant::QuarterWidth};
      for (auto widthVariant : widthVariants)
      {
        variantDescription.WidthVariant = widthVariant;
        GlyphOverflow variantGlyphOverflow;
        auto runWidth = widthWith(variantDescription, variantGlyphOverflow);
        if (runWidth <= emWidth)
        {
          width = runWidth;
          glyphOverflow = variantGlyphOverflow;
          description = variantDescription;
          fits = true;
          break;
        }
      }
    }
    if (!fits)
    {
      // As Chrome, the text is compressed horizontally to one em, where upstream shrinks the font.
      combined.HorizontalScale = description.ComputedSize / width;
      width = description.ComputedSize;
    }
    combined.Description = description;
    combined.Width = width;
    combined.Ascent = glyphOverflow.Top;
    combined.Descent = glyphOverflow.Bottom;
    return combined;
  }

  PointF CombinedTextOrigin(const CombinedText &combined, const RectF &boxRect) noexcept
  {
    // Visually centre the combined text's width, ascent and descent within the box.
    PointF result = boxRect.MinXMaxYCorner();
    SizeF combinedTextSize(combined.Width, combined.Ascent + combined.Descent);
    result.Move((boxRect.Size().TransposedSize() - combinedTextSize) / 2);
    result.Move(0, combined.Ascent);
    return result;
  }

  RenderCombineText::RenderCombineText(web::Text &textNode, utf8_string text) noexcept
      : RenderText(Type::CombineText, textNode, krys::move(text))
  {
    krys_debug_assert(IsRenderCombineText());
  }

  RenderCombineText::~RenderCombineText() noexcept = default;

  void RenderCombineText::StyleDidChange(css::StyleDifference diff,
                                         const css::ComputedStyle *oldStyle) noexcept
  {
    // Only cache a new font style if the old one actually changed, so width variants and shrinking to fit
    // aren't lost: the text isn't combined again unless the font changes.
    if (!oldStyle || !oldStyle->FontCascadeEqual(Style()))
    {
      _combineFontStyle = css::ComputedStyle::ClonePtr(Style());
    }

    RenderText::StyleDidChange(diff, oldStyle);

    if (_isCombined && SelfNeedsLayout())
    {
      // Layout combines the text again, so it's only uncombined when the style change needs a layout.
      RenderText::SetRenderedText(OriginalText());
      _isCombined = false;
    }

    _needsFontUpdate = true;
    CombineTextIfNeeded();
  }

  void RenderCombineText::SetRenderedText(utf8_string text) noexcept
  {
    RenderText::SetRenderedText(krys::move(text));

    _needsFontUpdate = true;
    CombineTextIfNeeded();
  }

  Maybe<PointF> RenderCombineText::ComputeTextOrigin(const RectF &boxRect) const noexcept
  {
    if (!_isCombined)
    {
      return null;
    }

    auto combined = CombinedText {};
    combined.Width = _combinedTextWidth;
    combined.Ascent = _combinedTextAscent;
    combined.Descent = _combinedTextDescent;
    return CombinedTextOrigin(combined, boxRect);
  }

  void RenderCombineText::CombineTextIfNeeded() noexcept
  {
    if (!_needsFontUpdate)
    {
      return;
    }

    // An ancestor may lay this out again when it's already combined.
    if (_isCombined)
    {
      RenderText::SetRenderedText(OriginalText());
    }

    _isCombined = false;
    _needsFontUpdate = false;

    // text-combine-upright only applies in vertical typographic modes.
    if (!GetWritingMode().IsVerticalTypographic())
    {
      return;
    }

    auto combined = CombineText(Style(), Text());
    _isCombined = true;
    _horizontalScale = combined.HorizontalScale;
    _combineFontStyle->SetFontDescription(FontCascadeDescription {combined.Description});
    StringBuilder objectReplacementCharacter;
    objectReplacementCharacter.Append(text::ObjectReplacementCharacter);
    RenderText::SetRenderedText(krys::move(objectReplacementCharacter).ToString());
    _combinedTextWidth = combined.Width;
    _combinedTextAscent = combined.Ascent;
    _combinedTextDescent = combined.Descent;
    SetNeedsLayout();
  }
}
