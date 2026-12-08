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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleBase+SettersInlines.hpp"

#define KRYS_SET_STYLE_PROPERTY_BASE(read, value, write)                                                     \
  do                                                                                                         \
  {                                                                                                          \
    if (!CompareEqual(read, value))                                                                          \
    {                                                                                                        \
      write;                                                                                                 \
    }                                                                                                        \
  } while (0)
#define KRYS_SET_STYLE_PROPERTY(read, write, value) KRYS_SET_STYLE_PROPERTY_BASE(read, value, write = value)
#define KRYS_SET(group, variable, value)                                                                     \
  KRYS_SET_STYLE_PROPERTY(group->variable, group.Access().variable, value)
#define KRYS_SET_NESTED(group, parent, variable, value)                                                      \
  KRYS_SET_STYLE_PROPERTY(group->parent->variable, group.Access().parent.Access().variable, value)
#define KRYS_SET_DOUBLY_NESTED(group, grandparent, parent, variable, value)                                  \
  KRYS_SET_STYLE_PROPERTY(group->grandparent->parent->variable,                                              \
                          group.Access().grandparent.Access().parent.Access().variable, value)
#define KRYS_SET_NESTED_STRUCT(group, parent, variable, value)                                               \
  KRYS_SET_STYLE_PROPERTY(group->parent.variable, group.Access().parent.variable, value)
#define KRYS_SET_STYLE_PROPERTY_PAIR(read, write, variable1, value1, variable2, value2)                      \
  do                                                                                                         \
  {                                                                                                          \
    auto &readable = *read;                                                                                  \
    if (!CompareEqual(readable.variable1, value1) || !CompareEqual(readable.variable2, value2))              \
    {                                                                                                        \
      auto &writable = write;                                                                                \
      writable.variable1 = value1;                                                                           \
      writable.variable2 = value2;                                                                           \
    }                                                                                                        \
  } while (0)
#define KRYS_SET_PAIR(group, variable1, value1, variable2, value2)                                           \
  KRYS_SET_STYLE_PROPERTY_PAIR(group, group.Access(), variable1, value1, variable2, value2)
#define KRYS_SET_NESTED_PAIR(group, parent, variable1, value1, variable2, value2)                            \
  KRYS_SET_STYLE_PROPERTY_PAIR(group->parent, group.Access().parent.Access(), variable1, value1, variable2,  \
                               value2)
#define KRYS_SET_DOUBLY_NESTED_PAIR(group, grandparent, parent, variable1, value1, variable2, value2)        \
  KRYS_SET_STYLE_PROPERTY_PAIR(group->grandparent->parent,                                                   \
                               group.Access().grandparent.Access().parent.Access(), variable1, value1,       \
                               variable2, value2)

namespace krys::web::style
{
  // FIXME: - Below are property setters that are not yet generated

  // FIXME: Support setters that need to return a `bool` value to indicate if the property changed.
  inline bool ComputedStyleProperties::SetDirection(text::TextDirection bidiDirection) noexcept
  {
    if (GetWritingMode().ComputedTextDirection() == bidiDirection)
    {
      return false;
    }
    _inheritedFlags.WritingMode.SetTextDirection(bidiDirection);
    return true;
  }

  inline bool ComputedStyleProperties::SetTextOrientation(TextOrientation textOrientation) noexcept
  {
    if (GetWritingMode().ComputedTextOrientation() == textOrientation)
    {
      return false;
    }
    _inheritedFlags.WritingMode.SetTextOrientation(textOrientation);
    return true;
  }

  inline bool ComputedStyleProperties::SetWritingMode(StyleWritingMode mode) noexcept
  {
    if (GetWritingMode().ComputedWritingMode() == mode)
    {
      return false;
    }
    _inheritedFlags.WritingMode.SetWritingMode(mode);
    return true;
  }

  inline bool ComputedStyleProperties::SetZoom(css::computed::Zoom zoom) noexcept
  {
    // Clamp the effective zoom value to avoid overflow in derived computations.
    // This matches other engines values for compatibility.
    constexpr float minEffectiveZoom = 1e-6f;
    constexpr float maxEffectiveZoom = 1e6f;
    std::ignore =
      SetUsedZoom(ClampTo<float>(UsedZoom() * Evaluate<float>(zoom), minEffectiveZoom, maxEffectiveZoom));

    if (CompareEqual(_nonInheritedData->RareData->Zoom, zoom))
    {
      return false;
    }
    _nonInheritedData.Access().RareData.Access().Zoom = zoom;
    return true;
  }

  // FIXME: Support properties that set more than one value when set.

  inline void ComputedStyleProperties::SetAppearance(css::computed::Appearance appearance) noexcept
  {
    KRYS_SET_NESTED_PAIR(_nonInheritedData, MiscData, Appearance, static_cast<unsigned>(appearance),
                         UsedAppearance, static_cast<unsigned>(appearance));
  }

  inline void ComputedStyleProperties::SetBlendMode(krys::BlendMode mode) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, RareData, EffectiveBlendMode, static_cast<unsigned>(mode));
    KRYS_SET(_rareInheritedData, IsInSubtreeWithBlendMode, mode != BlendMode::Normal);
  }

  inline void ComputedStyleProperties::SetDisplay(css::computed::Display value) noexcept
  {
    _nonInheritedFlags.OriginalDisplay = static_cast<unsigned>(value);
    _nonInheritedFlags.EffectiveDisplay = static_cast<unsigned>(value);
  }

  // FIXME: Support generating properties that have their storage spread out

  inline void ComputedStyleProperties::SetSpecifiedZIndex(css::computed::ZIndex index) noexcept
  {
    KRYS_SET_NESTED_PAIR(_nonInheritedData, BoxData, HasAutoSpecifiedZIndex,
                         static_cast<uint8>(index._isAuto), SpecifiedZIndexValue, index._value);
  }

  inline void ComputedStyleProperties::SetCursor(css::computed::Cursor cursor) noexcept
  {
    _inheritedFlags.CursorType = static_cast<unsigned>(cursor.Predefined);
    KRYS_SET(_rareInheritedData, CursorImages, krys::move(cursor.Images));
  }

  // MARK: Support Font properties

  inline void ComputedStyleProperties::SetTextSpacingTrim(css::computed::TextSpacingTrim value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.SpacingTrim = value.Platform(); });
  }

  inline void ComputedStyleProperties::SetTextAutospace(css::computed::TextAutospace value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Autospace = ConvertToPlatform(value); });
  }

  inline void ComputedStyleProperties::SetFontSize(float size) noexcept
  {
    // size must be specifiedSize if Text Autosizing is enabled, but computedSize if text
    // zoom is enabled (if neither is enabled it's irrelevant as they're probably the same).

    krys_debug_assert(std::isfinite(size));
    if (!std::isfinite(size) || size < 0)
    {
      size = 0;
    }
    else
    {
      size = std::min(MaximumAllowedFontSize, size);
    }

    UpdateFontDescription(
      [&](FontCascadeDescription &font)
      {
        font.SpecifiedSize = size;
        font.SetComputedSize(size);
      });

    // Whenever the font size changes, letter-spacing and word-spacing, which are dependent on font-size, must
    // be re-synchronized.
    SynchronizeLetterSpacingWithFontCascade();
    SynchronizeWordSpacingWithFontCascade();
  }

  inline void ComputedStyleProperties::SetFontSizeAdjust(css::computed::FontSizeAdjust sizeAdjust) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.SizeAdjust = sizeAdjust.Platform(); });
  }

  inline void ComputedStyleProperties::SetFontOpticalSizing(web::FontOpticalSizing opticalSizing) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.OpticalSizing = opticalSizing; });
  }

  inline void ComputedStyleProperties::SetFontFamily(css::computed::FontFamilies families) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Families = families.TakePlatform(); });
  }

  inline void
    ComputedStyleProperties::SetFontFeatureSettings(css::computed::FontFeatureSettings settings) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.FeatureSettings = settings.TakePlatform(); });
  }

  inline void
    ComputedStyleProperties::SetFontVariationSettings(css::computed::FontVariationSettings settings) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.VariationSettings = settings.TakePlatform(); });
  }

  inline void ComputedStyleProperties::SetFontWeight(css::computed::FontWeight value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Selection.Weight = value.Platform(); });
  }

  inline void ComputedStyleProperties::SetFontWidth(css::computed::FontWidth value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Selection.Width = value.Platform(); });
  }

  inline void ComputedStyleProperties::SetFontStyle(css::computed::FontStyle style) noexcept
  {
    UpdateFontDescription(
      [&](FontCascadeDescription &font)
      {
        font.Selection.Slope = style.PlatformSlope();
        font.StyleAxis = style.PlatformAxis();
      });
  }

  inline void ComputedStyleProperties::SetFontPalette(const css::computed::FontPalette &value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Palette = value.Platform(); });
  }

  inline void ComputedStyleProperties::SetFontKerning(Kerning value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.FontKerning = value; });
  }

  inline void ComputedStyleProperties::SetFontSynthesisSmallCaps(FontSynthesisLonghandValue value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Synthesis.SmallCaps = value; });
  }

  inline void ComputedStyleProperties::SetFontSynthesisStyle(FontSynthesisLonghandValue value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Synthesis.Style = value; });
  }

  inline void ComputedStyleProperties::SetFontSynthesisWeight(FontSynthesisLonghandValue value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Synthesis.Weight = value; });
  }

  inline void
    ComputedStyleProperties::SetFontVariantAlternates(css::computed::FontVariantAlternates value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.Alternates = value.TakePlatform(); });
  }

  inline void ComputedStyleProperties::SetFontVariantCaps(web::FontVariantCaps value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Variants.Caps = value; });
  }

  inline void
    ComputedStyleProperties::SetFontVariantEastAsian(css::computed::FontVariantEastAsian value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.SetEastAsian(value.GetPlatform()); });
  }

  inline void ComputedStyleProperties::SetFontVariantEmoji(web::FontVariantEmoji value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Variants.Emoji = value; });
  }

  inline void
    ComputedStyleProperties::SetFontVariantLigatures(css::computed::FontVariantLigatures value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.SetLigatures(value.GetPlatform()); });
  }

  inline void ComputedStyleProperties::SetFontVariantNumeric(css::computed::FontVariantNumeric value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.SetNumeric(value.GetPlatform()); });
  }

  inline void ComputedStyleProperties::SetFontVariantPosition(web::FontVariantPosition value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Variants.Position = value; });
  }

  inline void ComputedStyleProperties::SetLocale(css::computed::ContentLanguage value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Locale = FontLocale {value.TakePlatform()}; });
  }

  inline void ComputedStyleProperties::SetTextRendering(TextRenderingMode value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.RenderingMode = value; });
  }
}

#undef KRYS_SET
#undef KRYS_SET_DOUBLY_NESTED
#undef KRYS_SET_DOUBLY_NESTED_PAIR
#undef KRYS_SET_NESTED
#undef KRYS_SET_NESTED_PAIR
#undef KRYS_SET_NESTED_STRUCT
#undef KRYS_SET_PAIR
#undef KRYS_SET_STYLE_PROPERTY
#undef KRYS_SET_STYLE_PROPERTY_BASE
#undef KRYS_SET_STYLE_PROPERTY_PAIR
