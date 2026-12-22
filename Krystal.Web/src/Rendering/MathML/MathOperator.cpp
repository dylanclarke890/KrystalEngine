/*
 * Copyright (C) 2016 Igalia S.L. All rights reserved.
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/MathML/MathOperator.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Text/Glyph.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    constexpr char32 RadicalOperator = 0x221A;
    constexpr uint32 MaximumExtensionCount = 128;

    KRYS_NODISCARD RectF BoundsForGlyph(const GlyphData &data) noexcept
    {
      return data.Font ? data.Font->BoundsForGlyph(data.Glyph) : RectF();
    }

    KRYS_NODISCARD float HeightForGlyph(const GlyphData &data) noexcept
    {
      return BoundsForGlyph(data).Height();
    }

    void GetAscentAndDescentForGlyph(const GlyphData &data, LayoutUnit &ascent, LayoutUnit &descent) noexcept
    {
      RectF bounds = BoundsForGlyph(data);
      ascent = LayoutUnit(-bounds.Y());
      descent = LayoutUnit(bounds.MaxY());
    }

    KRYS_NODISCARD float AdvanceWidthForGlyph(const GlyphData &data) noexcept
    {
      return data.Font ? data.Font->WidthForGlyph(data.Glyph) : 0;
    }

    // FIXME: This hardcoded data can be removed when OpenType MATH font are widely available
    // (http://wkbug/156837).
    struct StretchyCharacter
    {
      char32 Character;
      char16 TopChar;
      char16 ExtensionChar;
      char16 BottomChar;
      char16 MiddleChar;
    };

    constexpr Array<StretchyCharacter, 14> StretchyCharacters {{
      {0x28, 0x239B, 0x239C, 0x239D, 0x0},    // left parenthesis
      {0x29, 0x239E, 0x239F, 0x23A0, 0x0},    // right parenthesis
      {0x5B, 0x23A1, 0x23A2, 0x23A3, 0x0},    // left square bracket
      {0x5D, 0x23A4, 0x23A5, 0x23A6, 0x0},    // right square bracket
      {0x7B, 0x23A7, 0x23AA, 0x23A9, 0x23A8}, // left curly bracket
      {0x7D, 0x23AB, 0x23AA, 0x23AD, 0x23AC}, // right curly bracket
      {0x2308, 0x23A1, 0x23A2, 0x23A2, 0x0},  // left ceiling
      {0x2309, 0x23A4, 0x23A5, 0x23A5, 0x0},  // right ceiling
      {0x230A, 0x23A2, 0x23A2, 0x23A3, 0x0},  // left floor
      {0x230B, 0x23A5, 0x23A5, 0x23A6, 0x0},  // right floor
      {0x7C, 0x7C, 0x7C, 0x7C, 0x0},          // vertical bar
      {0x2016, 0x2016, 0x2016, 0x2016, 0x0},  // double vertical line
      {0x2225, 0x2225, 0x2225, 0x2225, 0x0},  // parallel to
      {0x222B, 0x2320, 0x23AE, 0x2321, 0x0},  // integral sign
    }};

    KRYS_NODISCARD GlyphData GlyphDataForCodePointOrFallbackGlyph(const css::ComputedStyle &style,
                                                                  char32 codePoint,
                                                                  text::Glyph fallbackGlyph) noexcept
    {
      if (codePoint)
      {
        return style.GetFontCascade().GlyphDataForCharacter(codePoint, false);
      }

      GlyphData fallback;

      if (fallbackGlyph)
      {
        fallback.Glyph = fallbackGlyph;
        fallback.Font = CreateWeakPtr(style.GetFontCascade().PrimaryFont().get());
      }

      return fallback;
    }

    // The MathML specification recommends avoiding combining characters.
    // See https://www.w3.org/TR/MathML/chapter7.html#chars.comb-chars
    // However, many math fonts do not provide constructions for the non-combining equivalent.
    constexpr Array<Array<char32, 3>, 6> CharacterFallback {{
      {0x005E, 0x0302, 0},      // CIRCUMFLEX ACCENT
      {0x005F, 0x0332, 0},      // LOW LINE
      {0x007E, 0x0303, 0},      // TILDE
      {0x00AF, 0x0304, 0x0305}, // MACRON
      {0x02C6, 0x0302, 0},      // MODIFIER LETTER CIRCUMFLEX ACCENT
      {0x02C7, 0x030C, 0},      // CARON
    }};
  }

  void MathOperator::SetOperator(const css::ComputedStyle &style, char32 baseCharacter,
                                 Type operatorType) noexcept
  {
    _baseCharacter = baseCharacter;
    _operatorType = operatorType;
    Reset(style);
  }

  void MathOperator::Reset(const css::ComputedStyle &style) noexcept
  {
    _stretchType = StretchType::Unstretched;
    _maxPreferredWidth = 0;
    _width = 0;
    _ascent = 0;
    _descent = 0;
    _italicCorrection = 0;
    _radicalVerticalScale = 1;

    // We use the base size for the calculation of the preferred width.
    GlyphData baseGlyph;
    if (!GetBaseGlyph(style, baseGlyph))
    {
      return;
    }
    _maxPreferredWidth = _width = LayoutUnit(AdvanceWidthForGlyph(baseGlyph));
    GetAscentAndDescentForGlyph(baseGlyph, _ascent, _descent);

    if (_operatorType == Type::VerticalOperator)
    {
      // We also take into account the width of larger sizes for the calculation of the preferred width.
      CalculateStretchyData(style, true);
    }
    else if (_operatorType == Type::DisplayOperator)
    {
      // We can directly select the size variant and determine the final metrics.
      CalculateDisplayStyleLargeOperator(style);
    }
  }

  LayoutUnit MathOperator::StretchSize() const noexcept
  {
    krys_debug_assert(_operatorType == Type::VerticalOperator || _operatorType == Type::HorizontalOperator);
    return _operatorType == Type::VerticalOperator ? _ascent + _descent : _width;
  }

  bool MathOperator::GetGlyph(const css::ComputedStyle &style, char32 character, GlyphData &glyph) noexcept
  {
    const auto &fontCascade = style.GetFontCascade();
    glyph = fontCascade.GlyphDataForCharacter(character, style.GetWritingMode().IsBidiRTL());
    return glyph.Font && glyph.Font.get() == fontCascade.PrimaryFont().get();
  }

  void MathOperator::SetSizeVariant(const GlyphData &sizeVariant) noexcept
  {
    krys_debug_assert(sizeVariant.Font);
    krys_debug_assert(sizeVariant.Font->MathData());
    _stretchType = StretchType::SizeVariant;
    _variantGlyph = sizeVariant.Glyph;
    _width = LayoutUnit(AdvanceWidthForGlyph(sizeVariant));
    GetAscentAndDescentForGlyph(sizeVariant, _ascent, _descent);
  }

  void MathOperator::SetGlyphAssembly(const css::ComputedStyle &style,
                                      const GlyphAssemblyData &assemblyData) noexcept
  {
    krys_debug_assert(_operatorType == Type::VerticalOperator || _operatorType == Type::HorizontalOperator);
    _stretchType = StretchType::GlyphAssembly;
    _assembly = assemblyData;

    auto topOrRight = GlyphDataForCodePointOrFallbackGlyph(style, _assembly.TopOrRightCodePoint,
                                                           _assembly.TopOrRightFallbackGlyph);
    auto extension = GlyphDataForCodePointOrFallbackGlyph(style, _assembly.ExtensionCodePoint,
                                                          _assembly.ExtensionFallbackGlyph);
    auto middle =
      GlyphDataForCodePointOrFallbackGlyph(style, _assembly.MiddleCodePoint, _assembly.MiddleFallbackGlyph);
    auto bottomOrLeft = GlyphDataForCodePointOrFallbackGlyph(style, _assembly.BottomOrLeftCodePoint,
                                                             _assembly.BottomOrLeftFallbackGlyph);

    if (_operatorType == Type::VerticalOperator)
    {
      _width = 0;
      _width = std::max(_width, LayoutUnit(AdvanceWidthForGlyph(topOrRight)));
      _width = std::max(_width, LayoutUnit(AdvanceWidthForGlyph(extension)));
      _width = std::max(_width, LayoutUnit(AdvanceWidthForGlyph(bottomOrLeft)));
      _width = std::max(_width, LayoutUnit(AdvanceWidthForGlyph(middle)));
    }
    else
    {
      _ascent = 0;
      _descent = 0;
      LayoutUnit ascent, descent;
      for (const auto *part : {&bottomOrLeft, &extension, &topOrRight, &middle})
      {
        GetAscentAndDescentForGlyph(*part, ascent, descent);
        _ascent = std::max(_ascent, ascent);
        _descent = std::max(_descent, descent);
      }
    }
  }

  void MathOperator::GetMathVariantsWithFallback(
    const css::ComputedStyle &style, bool isVertical, List<text::Glyph> &sizeVariants,
    List<OpenTypeMathData::AssemblyPart> &assemblyParts) const noexcept
  {
    // In general, we first try and find contruction for the base glyph.
    GlyphData baseGlyph;
    if (!GetBaseGlyph(style, baseGlyph) || !baseGlyph.Font->MathData())
    {
      return;
    }
    baseGlyph.Font->MathData()->GetMathVariants(baseGlyph.Glyph, isVertical, sizeVariants, assemblyParts);
    if (!sizeVariants.empty() || !assemblyParts.empty())
    {
      return;
    }

    // Otherwise, we try and find fallback constructions using similar characters.
    for (const auto &fallbacks : CharacterFallback)
    {
      uint32 j = 0;
      if (fallbacks[j] == _baseCharacter)
      {
        for (j++; j < fallbacks.size() && fallbacks[j]; j++)
        {
          GlyphData glyphData;
          if (!GetGlyph(style, fallbacks[j], glyphData))
          {
            continue;
          }
          glyphData.Font->MathData()->GetMathVariants(glyphData.Glyph, isVertical, sizeVariants,
                                                      assemblyParts);
          if (!sizeVariants.empty() || !assemblyParts.empty())
          {
            return;
          }
        }
        break;
      }
    }
  }

  void MathOperator::CalculateDisplayStyleLargeOperator(const css::ComputedStyle &style) noexcept
  {
    krys_debug_assert(_operatorType == Type::DisplayOperator);

    GlyphData baseGlyph;
    if (!GetBaseGlyph(style, baseGlyph) || !baseGlyph.Font->MathData())
    {
      return;
    }

    const auto *mathData = baseGlyph.Font->MathData();
    float displayOperatorMinHeight =
      mathData->GetMathConstant(*baseGlyph.Font, OpenTypeMathData::MathConstant::DisplayOperatorMinHeight);

    List<text::Glyph> sizeVariants;
    List<OpenTypeMathData::AssemblyPart> assemblyParts;
    mathData->GetMathVariants(baseGlyph.Glyph, true, sizeVariants, assemblyParts);

    // We choose the first size variant that is larger than the expected displayOperatorMinHeight and
    // otherwise fallback to the largest variant.
    for (auto sizeVariant : sizeVariants)
    {
      GlyphData glyphData(sizeVariant, baseGlyph.Font.get());
      SetSizeVariant(glyphData);
      _maxPreferredWidth = _width;
      _italicCorrection = LayoutUnit(mathData->GetItalicCorrection(*glyphData.Font, glyphData.Glyph));
      if (HeightForGlyph(glyphData) >= displayOperatorMinHeight)
      {
        break;
      }
    }
  }

  bool MathOperator::CalculateGlyphAssemblyFallback(const List<OpenTypeMathData::AssemblyPart> &assemblyParts,
                                                    GlyphAssemblyData &assemblyData) noexcept
  {
    // The structure of the Open Type Math table is a bit more general than the one currently used by the
    // MathOperator code, so we try to fallback in a reasonable way.
    // FIXME: MathOperator should support the most general format
    // (https://bugs.webkit.org/show_bug.cgi?id=130327).
    // We use the approach of the copyComponents function in
    // github.com/mathjax/MathJax-dev/blob/master/fonts/OpenTypeMath/fontUtil.py

    // We count the number of non extender pieces.
    int32 nonExtenderCount = 0;
    for (const auto &part : assemblyParts)
    {
      if (!part.IsExtender)
      {
        nonExtenderCount++;
      }
    }
    if (nonExtenderCount > 3)
    {
      return false; // This is not supported: there are too many pieces.
    }

    // We now browse the list of pieces from left to right for horizontal operators and from bottom to top for
    // vertical operators.
    enum class PartType : uint8
    {
      Start,
      ExtenderBetweenStartAndMiddle,
      Middle,
      ExtenderBetweenMiddleAndEnd,
      End,
      None,
    };
    PartType expectedPartType = PartType::Start;
    assemblyData.ExtensionCodePoint = 0;
    assemblyData.ExtensionFallbackGlyph = 0;
    assemblyData.MiddleCodePoint = 0;
    assemblyData.MiddleFallbackGlyph = 0;
    for (const auto &part : assemblyParts)
    {
      if (nonExtenderCount < 3)
      {
        // If we only have at most two non-extenders then we skip the middle glyph.
        if (expectedPartType == PartType::ExtenderBetweenStartAndMiddle)
        {
          expectedPartType = PartType::ExtenderBetweenMiddleAndEnd;
        }
        else if (expectedPartType == PartType::Middle)
        {
          expectedPartType = PartType::End;
        }
      }
      if (part.IsExtender)
      {
        if (!assemblyData.ExtensionFallbackGlyph)
        {
          assemblyData.ExtensionFallbackGlyph = part.Glyph; // We copy the extender part.
        }
        else if (assemblyData.ExtensionFallbackGlyph != part.Glyph)
        {
          return false; // This is not supported: the assembly has different extenders.
        }

        switch (expectedPartType)
        {
          case PartType::Start:
            // We ignore the left/bottom part.
            expectedPartType = PartType::ExtenderBetweenStartAndMiddle;
            continue;
          case PartType::Middle:
            // We ignore the middle part.
            expectedPartType = PartType::ExtenderBetweenMiddleAndEnd;
            continue;
          case PartType::End:
          case PartType::None:
            // This is not supported: we got an unexpected extender.
            return false;
          case PartType::ExtenderBetweenStartAndMiddle:
          case PartType::ExtenderBetweenMiddleAndEnd:
            // We ignore multiple consecutive extenders.
            continue;
        }
      }

      switch (expectedPartType)
      {
        case PartType::Start:
          // We copy the left/bottom part.
          assemblyData.BottomOrLeftFallbackGlyph = part.Glyph;
          assemblyData.BottomOrLeftCodePoint = 0;
          expectedPartType = PartType::ExtenderBetweenStartAndMiddle;
          continue;
        case PartType::ExtenderBetweenStartAndMiddle:
        case PartType::Middle:
          // We copy the middle part.
          assemblyData.MiddleFallbackGlyph = part.Glyph;
          expectedPartType = PartType::ExtenderBetweenMiddleAndEnd;
          continue;
        case PartType::ExtenderBetweenMiddleAndEnd:
        case PartType::End:
          // We copy the right/top part.
          assemblyData.TopOrRightFallbackGlyph = part.Glyph;
          assemblyData.TopOrRightCodePoint = 0;
          expectedPartType = PartType::None;
          continue;
        case PartType::None:
          // This is not supported: we got an unexpected non-extender part.
          return false;
      }
    }

    if (!assemblyData.HasExtension())
    {
      return false; // This is not supported: we always assume that we have an extension glyph.
    }

    // If we don't have top/bottom glyphs, we use the extension glyph.
    if (!assemblyData.TopOrRightCodePoint && !assemblyData.TopOrRightFallbackGlyph)
    {
      assemblyData.TopOrRightFallbackGlyph = assemblyData.ExtensionFallbackGlyph;
    }
    if (!assemblyData.BottomOrLeftCodePoint && !assemblyData.BottomOrLeftFallbackGlyph)
    {
      assemblyData.BottomOrLeftFallbackGlyph = assemblyData.ExtensionFallbackGlyph;
    }

    return true;
  }

  void MathOperator::CalculateStretchyData(const css::ComputedStyle &style, bool calculateMaxPreferredWidth,
                                           LayoutUnit targetSize) noexcept
  {
    krys_debug_assert(_operatorType == Type::VerticalOperator || _operatorType == Type::HorizontalOperator);
    krys_debug_assert(!calculateMaxPreferredWidth || _operatorType == Type::VerticalOperator);
    bool isVertical = _operatorType == Type::VerticalOperator;

    GlyphData baseGlyph;
    if (!GetBaseGlyph(style, baseGlyph))
    {
      return;
    }

    if (!calculateMaxPreferredWidth)
    {
      // We do not stretch if the base glyph is large enough.
      float baseSize = isVertical ? HeightForGlyph(baseGlyph) : AdvanceWidthForGlyph(baseGlyph);
      if (targetSize <= baseSize)
      {
        return;
      }
    }

    GlyphAssemblyData assemblyData;
    if (baseGlyph.Font->MathData())
    {
      List<text::Glyph> sizeVariants;
      List<OpenTypeMathData::AssemblyPart> assemblyParts;
      GetMathVariantsWithFallback(style, isVertical, sizeVariants, assemblyParts);
      // We verify the size variants.
      for (auto sizeVariant : sizeVariants)
      {
        GlyphData glyphData(sizeVariant, baseGlyph.Font.get());
        if (calculateMaxPreferredWidth)
        {
          _maxPreferredWidth = std::max(_maxPreferredWidth, LayoutUnit(AdvanceWidthForGlyph(glyphData)));
        }
        else
        {
          SetSizeVariant(glyphData);
          LayoutUnit size {isVertical ? HeightForGlyph(glyphData) : AdvanceWidthForGlyph(glyphData)};
          if (size >= targetSize)
          {
            return;
          }
        }
      }

      // We verify if there is a construction.
      if (!CalculateGlyphAssemblyFallback(assemblyParts, assemblyData))
      {
        return;
      }
    }
    else
    {
      if (!isVertical)
      {
        return;
      }

      // If the font does not have a MATH table, we fallback to the Unicode-only constructions.
      const StretchyCharacter *stretchyCharacter = nullptr;
      for (const auto &character : StretchyCharacters)
      {
        if (character.Character == _baseCharacter)
        {
          stretchyCharacter = &character;
          break;
        }
      }

      // Unicode contains U+23B7 RADICAL SYMBOL BOTTOM but it is generally not provided by fonts without a
      // MATH table. Moreover, it's not clear what the proper vertical extender or top hook would be. Hence we
      // fallback to scaling the base glyph vertically.
      if (!calculateMaxPreferredWidth && _baseCharacter == RadicalOperator)
      {
        LayoutUnit height = _ascent + _descent;
        if (height > 0 && height < targetSize)
        {
          _radicalVerticalScale = targetSize.ToFloat() / height.ToFloat();
          _ascent *= _radicalVerticalScale;
          _descent *= _radicalVerticalScale;
        }
        return;
      }

      // If we didn't find a stretchy character set for this character, we don't know how to stretch it.
      if (!stretchyCharacter)
      {
        return;
      }

      // We convert the list of Unicode characters into a list of glyph data.
      assemblyData.TopOrRightCodePoint = stretchyCharacter->TopChar;
      assemblyData.ExtensionCodePoint = stretchyCharacter->ExtensionChar;
      assemblyData.BottomOrLeftCodePoint = stretchyCharacter->BottomChar;
      assemblyData.MiddleCodePoint = stretchyCharacter->MiddleChar;
    }

    auto topOrRight = GlyphDataForCodePointOrFallbackGlyph(style, assemblyData.TopOrRightCodePoint,
                                                           assemblyData.TopOrRightFallbackGlyph);
    auto extension = GlyphDataForCodePointOrFallbackGlyph(style, assemblyData.ExtensionCodePoint,
                                                          assemblyData.ExtensionFallbackGlyph);
    auto middle = GlyphDataForCodePointOrFallbackGlyph(style, assemblyData.MiddleCodePoint,
                                                       assemblyData.MiddleFallbackGlyph);
    auto bottomOrLeft = GlyphDataForCodePointOrFallbackGlyph(style, assemblyData.BottomOrLeftCodePoint,
                                                             assemblyData.BottomOrLeftFallbackGlyph);

    // If we are measuring the maximum width, verify each component.
    if (calculateMaxPreferredWidth)
    {
      for (const auto *part : {&topOrRight, &extension, &middle, &bottomOrLeft})
      {
        _maxPreferredWidth = std::max(_maxPreferredWidth, LayoutUnit(AdvanceWidthForGlyph(*part)));
      }
      return;
    }

    // We ensure that the size is large enough to avoid glyph overlaps.
    float minSize = isVertical
                      ? HeightForGlyph(topOrRight) + HeightForGlyph(middle) + HeightForGlyph(bottomOrLeft)
                      : AdvanceWidthForGlyph(bottomOrLeft) + AdvanceWidthForGlyph(middle)
                          + AdvanceWidthForGlyph(topOrRight);
    if (minSize > targetSize)
    {
      return;
    }

    SetGlyphAssembly(style, assemblyData);
  }

  void MathOperator::StretchTo(const css::ComputedStyle &style, LayoutUnit targetSize) noexcept
  {
    krys_debug_assert(_operatorType == Type::VerticalOperator || _operatorType == Type::HorizontalOperator);
    CalculateStretchyData(style, false, targetSize);
    if (_stretchType == StretchType::GlyphAssembly)
    {
      if (_operatorType == Type::VerticalOperator)
      {
        _ascent = targetSize;
        _descent = 0;
      }
      else
      {
        _width = targetSize;
      }
    }
  }

  LayoutRect MathOperator::PaintGlyph(GraphicsContext &context, const LayoutRect &paintRect,
                                      const GlyphData &data, const LayoutPoint &origin,
                                      GlyphPaintTrimming trim) noexcept
  {
    RectF glyphBounds = BoundsForGlyph(data);

    LayoutRect glyphPaintRect(origin,
                              LayoutSize(SizeF(glyphBounds.X() + glyphBounds.Width(), glyphBounds.Height())));
    glyphPaintRect.SetY(LayoutUnit(origin.Y() + glyphBounds.Y()));

    // In order to have glyphs fit snugly with one another we snap the connecting edges to pixel boundaries
    // and trim off one pixel. The pixel trim is to account for fonts that have edge pixels that have less
    // than full coverage. These edge pixels can introduce small seams between connected glyphs.
    RectF clipBounds = paintRect;
    switch (trim)
    {
      case GlyphPaintTrimming::TrimTop:
        glyphPaintRect.ShiftYEdgeTo(glyphPaintRect.Y().Ceil() + 1);
        clipBounds.ShiftYEdgeTo(glyphPaintRect.Y());
        break;
      case GlyphPaintTrimming::TrimBottom:
        glyphPaintRect.ShiftMaxYEdgeTo(glyphPaintRect.MaxY().Floor() - 1);
        clipBounds.ShiftMaxYEdgeTo(glyphPaintRect.MaxY());
        break;
      case GlyphPaintTrimming::TrimTopAndBottom:
        glyphPaintRect.ShiftYEdgeTo(glyphPaintRect.Y().Ceil() + 1);
        glyphPaintRect.ShiftMaxYEdgeTo(glyphPaintRect.MaxY().Floor() - 1);
        clipBounds.ShiftYEdgeTo(glyphPaintRect.Y());
        clipBounds.ShiftMaxYEdgeTo(glyphPaintRect.MaxY());
        break;
      case GlyphPaintTrimming::TrimLeft:
        glyphPaintRect.ShiftXEdgeTo(glyphPaintRect.X().Ceil() + 1);
        clipBounds.ShiftXEdgeTo(glyphPaintRect.X());
        break;
      case GlyphPaintTrimming::TrimRight:
        glyphPaintRect.ShiftMaxXEdgeTo(glyphPaintRect.MaxX().Floor() - 1);
        clipBounds.ShiftMaxXEdgeTo(glyphPaintRect.MaxX());
        break;
      case GlyphPaintTrimming::TrimLeftAndRight:
        glyphPaintRect.ShiftXEdgeTo(glyphPaintRect.X().Ceil() + 1);
        glyphPaintRect.ShiftMaxXEdgeTo(glyphPaintRect.MaxX().Floor() - 1);
        clipBounds.ShiftXEdgeTo(glyphPaintRect.X());
        clipBounds.ShiftMaxXEdgeTo(glyphPaintRect.MaxX());
    }

    // Clipping the enclosing RectI avoids any potential issues at joined edges.
    GraphicsContextStateSaver stateSaver(context);
    context.Clip(clipBounds);

    // FIXME: If we're just drawing a single glyph, why do we need to compute an advance?
    auto advance = SizeF(AdvanceWidthForGlyph(data), 0);
    context.DrawGlyphs(*data.Font, Span<const text::Glyph>(&data.Glyph, 1), Span<const SizeF>(&advance, 1),
                       PointF(origin));

    return glyphPaintRect;
  }

  void MathOperator::FillWithVerticalExtensionGlyph(const css::ComputedStyle &style, GraphicsContext &context,
                                                    const LayoutRect &paintRect, const LayoutPoint &from,
                                                    const LayoutPoint &to) noexcept
  {
    krys_debug_assert(_operatorType == Type::VerticalOperator);
    krys_debug_assert(_stretchType == StretchType::GlyphAssembly);

    auto extension = GlyphDataForCodePointOrFallbackGlyph(style, _assembly.ExtensionCodePoint,
                                                          _assembly.ExtensionFallbackGlyph);

    krys_debug_assert(extension.Font);
    krys_debug_assert(from.Y() <= to.Y());

    // If there is no space for the extension glyph, we don't need to do anything.
    if (from.Y() == to.Y())
    {
      return;
    }

    GraphicsContextStateSaver stateSaver(context);

    RectF glyphBounds = BoundsForGlyph(extension);

    // Clipping the extender region here allows us to draw the bottom extender glyph into the
    // regions of the bottom glyph without worrying about overdraw (hairy pixels) and simplifies later
    // clipping.
    LayoutRect clipBounds = paintRect;
    clipBounds.ShiftYEdgeTo(from.Y());
    clipBounds.ShiftMaxYEdgeTo(to.Y());
    context.Clip(RectF(clipBounds));

    // Trimming may remove up to two pixels from the top of the extender glyph, so we move it up by two
    // pixels.
    float offsetToGlyphTop = glyphBounds.Y() + 2;
    LayoutPoint glyphOrigin {from.X(), LayoutUnit(from.Y() - offsetToGlyphTop)};
    RectF lastPaintedGlyphRect {PointF(from), SizeF()};

    // In practice, only small stretch sizes are requested but we limit the number of glyphs to avoid hangs.
    for (uint32 extensionCount = 0;
         lastPaintedGlyphRect.MaxY() < to.Y() && extensionCount < MaximumExtensionCount; extensionCount++)
    {
      lastPaintedGlyphRect =
        RectF(PaintGlyph(context, paintRect, extension, glyphOrigin, GlyphPaintTrimming::TrimTopAndBottom));
      glyphOrigin.SetY(glyphOrigin.Y() + LayoutUnit(lastPaintedGlyphRect.Height()));

      // There's a chance that if the font size is small enough the glue glyph has been reduced to an empty
      // rectangle with trimming. In that case we just draw nothing.
      if (lastPaintedGlyphRect.IsEmpty())
      {
        break;
      }
    }
  }

  void MathOperator::FillWithHorizontalExtensionGlyph(const css::ComputedStyle &style,
                                                      GraphicsContext &context, const LayoutRect &paintRect,
                                                      const LayoutPoint &from, const LayoutPoint &to) noexcept
  {
    krys_debug_assert(_operatorType == Type::HorizontalOperator);
    krys_debug_assert(_stretchType == StretchType::GlyphAssembly);

    auto extension = GlyphDataForCodePointOrFallbackGlyph(style, _assembly.ExtensionCodePoint,
                                                          _assembly.ExtensionFallbackGlyph);

    krys_debug_assert(extension.Font);
    krys_debug_assert(from.X() <= to.X());
    krys_debug_assert(from.Y() == to.Y());

    // If there is no space for the extension glyph, we don't need to do anything.
    if (from.X() == to.X())
    {
      return;
    }

    GraphicsContextStateSaver stateSaver(context);

    // Clipping the extender region here allows us to draw the bottom extender glyph into the
    // regions of the bottom glyph without worrying about overdraw (hairy pixels) and simplifies later
    // clipping.
    LayoutRect clipBounds = paintRect;
    clipBounds.ShiftXEdgeTo(from.X());
    clipBounds.ShiftMaxXEdgeTo(to.X());
    context.Clip(RectF(clipBounds));

    // Trimming may remove up to two pixels from the left of the extender glyph, so we move it left by two
    // pixels.
    float offsetToGlyphLeft = -2;
    LayoutPoint glyphOrigin {LayoutUnit(from.X() + offsetToGlyphLeft), from.Y()};
    RectF lastPaintedGlyphRect {PointF(from), SizeF()};

    // In practice, only small stretch sizes are requested but we limit the number of glyphs to avoid hangs.
    for (uint32 extensionCount = 0;
         lastPaintedGlyphRect.MaxX() < to.X() && extensionCount < MaximumExtensionCount; extensionCount++)
    {
      lastPaintedGlyphRect =
        RectF(PaintGlyph(context, paintRect, extension, glyphOrigin, GlyphPaintTrimming::TrimLeftAndRight));
      glyphOrigin.SetX(glyphOrigin.X() + LayoutUnit(lastPaintedGlyphRect.Width()));

      // There's a chance that if the font size is small enough the glue glyph has been reduced to an empty
      // rectangle with trimming. In that case we just draw nothing.
      if (lastPaintedGlyphRect.IsEmpty())
      {
        break;
      }
    }
  }

  void MathOperator::PaintVerticalGlyphAssembly(const css::ComputedStyle &style, GraphicsContext &context,
                                                const LayoutRect &paintRect,
                                                const LayoutPoint &paintOffset) noexcept
  {
    krys_debug_assert(_operatorType == Type::VerticalOperator);
    krys_debug_assert(_stretchType == StretchType::GlyphAssembly);

    auto topOrRight = GlyphDataForCodePointOrFallbackGlyph(style, _assembly.TopOrRightCodePoint,
                                                           _assembly.TopOrRightFallbackGlyph);
    auto bottomOrLeft = GlyphDataForCodePointOrFallbackGlyph(style, _assembly.BottomOrLeftCodePoint,
                                                             _assembly.BottomOrLeftFallbackGlyph);

    // No font can be found for a code point.
    if (!topOrRight.Font || !bottomOrLeft.Font)
    {
      return;
    }

    // We are positioning the glyphs so that the edge of the tight glyph bounds line up exactly with the edges
    // of our paint box.
    LayoutPoint operatorTopLeft = paintOffset;
    RectF topGlyphBounds = BoundsForGlyph(topOrRight);
    LayoutPoint topGlyphOrigin {operatorTopLeft.X(), LayoutUnit(operatorTopLeft.Y() - topGlyphBounds.Y())};
    LayoutRect topGlyphPaintRect =
      PaintGlyph(context, paintRect, topOrRight, topGlyphOrigin, GlyphPaintTrimming::TrimBottom);

    RectF bottomGlyphBounds = BoundsForGlyph(bottomOrLeft);
    LayoutPoint bottomGlyphOrigin {
      operatorTopLeft.X(),
      LayoutUnit(operatorTopLeft.Y() + StretchSize() - (bottomGlyphBounds.Height() + bottomGlyphBounds.Y()))};
    LayoutRect bottomGlyphPaintRect =
      PaintGlyph(context, paintRect, bottomOrLeft, bottomGlyphOrigin, GlyphPaintTrimming::TrimTop);

    if (_assembly.HasMiddle())
    {
      auto middle =
        GlyphDataForCodePointOrFallbackGlyph(style, _assembly.MiddleCodePoint, _assembly.MiddleFallbackGlyph);

      // Center the glyph origin between the start and end glyph paint extents. Then shift it half the paint
      // height toward the bottom glyph.
      RectF middleGlyphBounds = BoundsForGlyph(middle);
      LayoutPoint middleGlyphOrigin(operatorTopLeft.X(), topGlyphOrigin.Y());
      middleGlyphOrigin.MoveBy(LayoutPoint(0, (bottomGlyphPaintRect.Y() - topGlyphPaintRect.MaxY()) / 2));
      middleGlyphOrigin.MoveBy(LayoutPoint(0, LayoutUnit(middleGlyphBounds.Height() / 2)));

      LayoutRect middleGlyphPaintRect =
        PaintGlyph(context, paintRect, middle, middleGlyphOrigin, GlyphPaintTrimming::TrimTopAndBottom);
      FillWithVerticalExtensionGlyph(style, context, paintRect, topGlyphPaintRect.MinXMaxYCorner(),
                                     middleGlyphPaintRect.MinXMinYCorner());
      FillWithVerticalExtensionGlyph(style, context, paintRect, middleGlyphPaintRect.MinXMaxYCorner(),
                                     bottomGlyphPaintRect.MinXMinYCorner());
    }
    else
    {
      FillWithVerticalExtensionGlyph(style, context, paintRect, topGlyphPaintRect.MinXMaxYCorner(),
                                     bottomGlyphPaintRect.MinXMinYCorner());
    }
  }

  void MathOperator::PaintHorizontalGlyphAssembly(const css::ComputedStyle &style, GraphicsContext &context,
                                                  const LayoutRect &paintRect,
                                                  const LayoutPoint &paintOffset) noexcept
  {
    krys_debug_assert(_operatorType == Type::HorizontalOperator);
    krys_debug_assert(_stretchType == StretchType::GlyphAssembly);

    auto topOrRight = GlyphDataForCodePointOrFallbackGlyph(style, _assembly.TopOrRightCodePoint,
                                                           _assembly.TopOrRightFallbackGlyph);
    auto bottomOrLeft = GlyphDataForCodePointOrFallbackGlyph(style, _assembly.BottomOrLeftCodePoint,
                                                             _assembly.BottomOrLeftFallbackGlyph);

    // No font can be found for a code point.
    if (!topOrRight.Font || !bottomOrLeft.Font)
    {
      return;
    }

    // We are positioning the glyphs so that the edge of the tight glyph bounds line up exactly with the edges
    // of our paint box.
    LayoutPoint operatorTopLeft = paintOffset;
    LayoutUnit baselineY = operatorTopLeft.Y() + _ascent;
    LayoutPoint leftGlyphOrigin(operatorTopLeft.X(), baselineY);
    LayoutRect leftGlyphPaintRect =
      PaintGlyph(context, paintRect, bottomOrLeft, leftGlyphOrigin, GlyphPaintTrimming::TrimRight);

    RectF rightGlyphBounds = BoundsForGlyph(topOrRight);
    LayoutPoint rightGlyphOrigin {LayoutUnit(operatorTopLeft.X() + StretchSize() - rightGlyphBounds.Width()),
                                  baselineY};
    LayoutRect rightGlyphPaintRect =
      PaintGlyph(context, paintRect, topOrRight, rightGlyphOrigin, GlyphPaintTrimming::TrimLeft);

    if (_assembly.HasMiddle())
    {
      auto middle =
        GlyphDataForCodePointOrFallbackGlyph(style, _assembly.MiddleCodePoint, _assembly.MiddleFallbackGlyph);

      // Center the glyph origin between the start and end glyph paint extents.
      LayoutPoint middleGlyphOrigin(operatorTopLeft.X(), baselineY);
      middleGlyphOrigin.MoveBy(LayoutPoint((rightGlyphPaintRect.X() - leftGlyphPaintRect.MaxX()) / 2, 0));
      LayoutRect middleGlyphPaintRect =
        PaintGlyph(context, paintRect, middle, middleGlyphOrigin, GlyphPaintTrimming::TrimLeftAndRight);
      FillWithHorizontalExtensionGlyph(style, context, paintRect,
                                       LayoutPoint(leftGlyphPaintRect.MaxX(), baselineY),
                                       LayoutPoint(middleGlyphPaintRect.X(), baselineY));
      FillWithHorizontalExtensionGlyph(style, context, paintRect,
                                       LayoutPoint(middleGlyphPaintRect.MaxX(), baselineY),
                                       LayoutPoint(rightGlyphPaintRect.X(), baselineY));
    }
    else
    {
      FillWithHorizontalExtensionGlyph(style, context, paintRect,
                                       LayoutPoint(leftGlyphPaintRect.MaxX(), baselineY),
                                       LayoutPoint(rightGlyphPaintRect.X(), baselineY));
    }
  }

  void MathOperator::Paint(const css::ComputedStyle &style, GraphicsContext &context,
                           const LayoutRect &paintRect, const LayoutPoint &paintOffset,
                           float deviceScaleFactor) noexcept
  {
    if (context.PaintingDisabled() || css::used::Visibility(style) != css::computed::Visibility::Visible)
    {
      return;
    }

    GraphicsContextStateSaver stateSaver(context);
    context.SetFillColor(style.ColorResolvingCurrentColor(css::PropertyId::Color));

    // For a radical character, we may need some scale transform to stretch it vertically or mirror it.
    if (_baseCharacter == RadicalOperator)
    {
      float radicalHorizontalScale = style.GetWritingMode().IsBidiLTR() ? 1.0f : -1.0f;
      if (radicalHorizontalScale == -1 || _radicalVerticalScale > 1)
      {
        LayoutPoint scaleOrigin = paintOffset;
        scaleOrigin.Move(_width / 2, 0_lu);
        context.ConcatTransform(AffineTransform()
                                  .Translate(PointF(scaleOrigin))
                                  .Scale(radicalHorizontalScale, _radicalVerticalScale)
                                  .Translate(-PointF(scaleOrigin)));
      }
    }

    if (_stretchType == StretchType::GlyphAssembly)
    {
      if (_operatorType == Type::VerticalOperator)
      {
        PaintVerticalGlyphAssembly(style, context, paintRect, paintOffset);
      }
      else
      {
        PaintHorizontalGlyphAssembly(style, context, paintRect, paintOffset);
      }
      return;
    }

    GlyphData glyphData;
    krys_debug_assert(_stretchType == StretchType::Unstretched || _stretchType == StretchType::SizeVariant);
    if (!GetBaseGlyph(style, glyphData))
    {
      return;
    }
    if (_stretchType == StretchType::SizeVariant)
    {
      glyphData.Glyph = _variantGlyph;
    }

    auto operatorTopLeft = paintOffset;
    auto glyphBounds = BoundsForGlyph(glyphData);
    auto operatorOrigin =
      LayoutPoint {operatorTopLeft.X(), LayoutUnit(operatorTopLeft.Y() - glyphBounds.Y())};

    PointF origin(operatorOrigin);
    if (style.GetWritingMode().IsHorizontal())
    {
      origin.SetY(RoundToDevicePixel(operatorOrigin.Y(), deviceScaleFactor));
    }
    else
    {
      origin.SetX(RoundToDevicePixel(operatorOrigin.X(), deviceScaleFactor));
    }

    // FIXME: If we're just drawing a single glyph, why do we need to compute an advance?
    auto advance = SizeF(AdvanceWidthForGlyph(glyphData), 0);
    context.DrawGlyphs(*glyphData.Font, Span<const text::Glyph>(&glyphData.Glyph, 1),
                       Span<const SizeF>(&advance, 1), origin);
  }
}
