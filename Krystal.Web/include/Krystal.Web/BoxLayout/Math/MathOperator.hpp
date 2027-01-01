/*
 * Copyright (C) 2016 Igalia S.L. All rights reserved.
 * Copyright (C) 2016 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/Graphics/Fonts/GlyphPage.hpp"
#include "Krystal.Web/Graphics/Fonts/OpenTypeMathData.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class GraphicsContext;

  /// @brief The glyphs of an operator character: its base glyph, a larger size variant, or a glyph assembly
  /// stretched to a size, measured and painted.
  class MathOperator
  {
  public:
    enum class Type : uint8
    {
      NormalOperator,
      DisplayOperator,
      VerticalOperator,
      HorizontalOperator,
    };

  private:
    struct GlyphAssemblyData
    {
      char32 TopOrRightCodePoint {0};
      text::Glyph TopOrRightFallbackGlyph {0};
      char32 ExtensionCodePoint {0};
      text::Glyph ExtensionFallbackGlyph {0};
      char32 BottomOrLeftCodePoint {0};
      text::Glyph BottomOrLeftFallbackGlyph {0};
      char32 MiddleCodePoint {0};
      text::Glyph MiddleFallbackGlyph {0};

      KRYS_NODISCARD bool HasExtension() const noexcept
      {
        return ExtensionCodePoint || ExtensionFallbackGlyph;
      }

      KRYS_NODISCARD bool HasMiddle() const noexcept
      {
        return MiddleCodePoint || MiddleFallbackGlyph;
      }
    };

    enum class StretchType : uint8
    {
      Unstretched,
      SizeVariant,
      GlyphAssembly,
    };

    enum class GlyphPaintTrimming : uint8
    {
      TrimTop,
      TrimBottom,
      TrimTopAndBottom,
      TrimLeft,
      TrimRight,
      TrimLeftAndRight,
    };

    char32 _baseCharacter {0};
    Type _operatorType {Type::NormalOperator};
    StretchType _stretchType {StretchType::Unstretched};
    text::Glyph _variantGlyph {0};
    GlyphAssemblyData _assembly;
    LayoutUnit _maxPreferredWidth {0};
    LayoutUnit _width {0};
    LayoutUnit _ascent {0};
    LayoutUnit _descent {0};
    LayoutUnit _italicCorrection {0};
    float _radicalVerticalScale {1};

  public:
    MathOperator() noexcept = default;

    void SetOperator(const css::ComputedStyle &style, char32 baseCharacter, Type operatorType) noexcept;

    void Reset(const css::ComputedStyle &style) noexcept;

    KRYS_NODISCARD LayoutUnit Width() const noexcept
    {
      return _width;
    }

    KRYS_NODISCARD LayoutUnit MaxPreferredWidth() const noexcept
    {
      return _maxPreferredWidth;
    }

    KRYS_NODISCARD LayoutUnit Ascent() const noexcept
    {
      return _ascent;
    }

    KRYS_NODISCARD LayoutUnit Descent() const noexcept
    {
      return _descent;
    }

    KRYS_NODISCARD LayoutUnit ItalicCorrection() const noexcept
    {
      return _italicCorrection;
    }

    void StretchTo(const css::ComputedStyle &style, LayoutUnit targetSize) noexcept;

    /// @brief Paints the glyphs with their top left at @p paintOffset. @p paintRect is what's being painted:
    /// the parts of an assembly are clipped to it, less the edges they join at.
    void Paint(const css::ComputedStyle &style, GraphicsContext &context, const LayoutRect &paintRect,
               const LayoutPoint &paintOffset, float deviceScaleFactor) noexcept;

  private:
    KRYS_NODISCARD LayoutUnit StretchSize() const noexcept;

    KRYS_NODISCARD static bool GetGlyph(const css::ComputedStyle &style, char32 character,
                                        GlyphData &glyph) noexcept;

    KRYS_NODISCARD bool GetBaseGlyph(const css::ComputedStyle &style, GlyphData &baseGlyph) const noexcept
    {
      return GetGlyph(style, _baseCharacter, baseGlyph);
    }

    void SetSizeVariant(const GlyphData &sizeVariant) noexcept;

    void SetGlyphAssembly(const css::ComputedStyle &style, const GlyphAssemblyData &assemblyData) noexcept;

    void GetMathVariantsWithFallback(const css::ComputedStyle &style, bool isVertical,
                                     List<text::Glyph> &sizeVariants,
                                     List<OpenTypeMathData::AssemblyPart> &assemblyParts) const noexcept;

    void CalculateDisplayStyleLargeOperator(const css::ComputedStyle &style) noexcept;

    void CalculateStretchyData(const css::ComputedStyle &style, bool calculateMaxPreferredWidth,
                               LayoutUnit targetSize = 0_lu) noexcept;

    KRYS_NODISCARD static bool
      CalculateGlyphAssemblyFallback(const List<OpenTypeMathData::AssemblyPart> &assemblyParts,
                                     GlyphAssemblyData &assemblyData) noexcept;

    static LayoutRect PaintGlyph(GraphicsContext &context, const LayoutRect &paintRect, const GlyphData &data,
                                 const LayoutPoint &origin, GlyphPaintTrimming trim) noexcept;

    void FillWithVerticalExtensionGlyph(const css::ComputedStyle &style, GraphicsContext &context,
                                        const LayoutRect &paintRect, const LayoutPoint &from,
                                        const LayoutPoint &to) noexcept;

    void FillWithHorizontalExtensionGlyph(const css::ComputedStyle &style, GraphicsContext &context,
                                          const LayoutRect &paintRect, const LayoutPoint &from,
                                          const LayoutPoint &to) noexcept;

    void PaintVerticalGlyphAssembly(const css::ComputedStyle &style, GraphicsContext &context,
                                    const LayoutRect &paintRect, const LayoutPoint &paintOffset) noexcept;

    void PaintHorizontalGlyphAssembly(const css::ComputedStyle &style, GraphicsContext &context,
                                      const LayoutRect &paintRect, const LayoutPoint &paintOffset) noexcept;
  };
}
