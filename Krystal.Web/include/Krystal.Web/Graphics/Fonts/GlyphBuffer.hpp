/*
 * Copyright (C) 2006-2020 Apple Inc. All rights reserved.
 * Copyright (C) 2007-2008 Torch Mobile Inc.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Text/Glyph.hpp"
#include <limits>
#include <utility>

namespace krys::web
{
  constexpr text::Glyph DeletedGlyph = 0xFFFF;

  class Font;

  /// @brief The glyphs of a run of text, with the font, advance, origin and string offset of each.
  class GlyphBuffer
  {
  private:
    SmallList<const Font *, 1'024> _fonts;
    SmallList<text::Glyph, 1'024> _glyphs;
    SmallList<SizeF, 1'024> _advances;
    SmallList<PointF, 1'024> _origins;
    SmallList<uint32, 1'024> _offsetsInString;
    SizeF _initialAdvance {SizeF {}};

  public:
    constexpr static uint32 NoOffset = std::numeric_limits<uint32>::max();

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return _fonts.empty();
    }

    KRYS_NODISCARD uint32 Size() const noexcept
    {
      return static_cast<uint32>(_fonts.size());
    }

    void Clear() noexcept
    {
      _fonts.clear();
      _glyphs.clear();
      _advances.clear();
      _origins.clear();
      _offsetsInString.clear();
    }

    KRYS_NODISCARD Span<const Font *> Fonts(size_t from = 0, size_t count = std::dynamic_extent) noexcept
    {
      return Span<const Font *> {_fonts}.subspan(from, count);
    }

    KRYS_NODISCARD Span<text::Glyph> Glyphs(size_t from = 0, size_t count = std::dynamic_extent) noexcept
    {
      return Span<text::Glyph> {_glyphs}.subspan(from, count);
    }

    KRYS_NODISCARD Span<SizeF> Advances(size_t from = 0, size_t count = std::dynamic_extent) noexcept
    {
      return Span<SizeF> {_advances}.subspan(from, count);
    }

    KRYS_NODISCARD Span<PointF> Origins(size_t from = 0, size_t count = std::dynamic_extent) noexcept
    {
      return Span<PointF> {_origins}.subspan(from, count);
    }

    KRYS_NODISCARD Span<uint32> OffsetsInString(size_t from = 0, size_t count = std::dynamic_extent) noexcept
    {
      return Span<uint32> {_offsetsInString}.subspan(from, count);
    }

    KRYS_NODISCARD Span<const Font *const> Fonts(size_t from = 0,
                                                 size_t count = std::dynamic_extent) const noexcept
    {
      return Span<const Font *const> {_fonts}.subspan(from, count);
    }

    KRYS_NODISCARD Span<const text::Glyph> Glyphs(size_t from = 0,
                                                  size_t count = std::dynamic_extent) const noexcept
    {
      return Span<const text::Glyph> {_glyphs}.subspan(from, count);
    }

    KRYS_NODISCARD Span<const SizeF> Advances(size_t from = 0,
                                              size_t count = std::dynamic_extent) const noexcept
    {
      return Span<const SizeF> {_advances}.subspan(from, count);
    }

    KRYS_NODISCARD Span<const PointF> Origins(size_t from = 0,
                                              size_t count = std::dynamic_extent) const noexcept
    {
      return Span<const PointF> {_origins}.subspan(from, count);
    }

    KRYS_NODISCARD Span<const uint32> OffsetsInString(size_t from = 0,
                                                      size_t count = std::dynamic_extent) const noexcept
    {
      return Span<const uint32> {_offsetsInString}.subspan(from, count);
    }

    KRYS_NODISCARD const Font &FontAt(size_t index) const noexcept
    {
      krys_debug_assert(_fonts[index]);
      return *_fonts[index];
    }

    KRYS_NODISCARD text::Glyph GlyphAt(size_t index) const noexcept
    {
      return _glyphs[index];
    }

    KRYS_NODISCARD SizeF &AdvanceAt(size_t index) noexcept
    {
      return _advances[index];
    }

    KRYS_NODISCARD SizeF AdvanceAt(size_t index) const noexcept
    {
      return _advances[index];
    }

    KRYS_NODISCARD uint32 UncheckedStringOffsetAt(size_t index) const noexcept
    {
      return _offsetsInString[index];
    }

    KRYS_NODISCARD Maybe<uint32> CheckedStringOffsetAt(size_t index, uint32 stringLength) const noexcept
    {
      auto result = UncheckedStringOffsetAt(index);
      if (result >= stringLength)
      {
        return null;
      }
      return result;
    }

    void SetInitialAdvance(SizeF initialAdvance) noexcept
    {
      _initialAdvance = initialAdvance;
    }

    KRYS_NODISCARD const SizeF &InitialAdvance() const noexcept
    {
      return _initialAdvance;
    }

    void ExpandInitialAdvance(float width) noexcept
    {
      _initialAdvance.SetWidth(_initialAdvance.Width() + width);
    }

    void ExpandInitialAdvance(SizeF additionalAdvance) noexcept
    {
      _initialAdvance.SetWidth(_initialAdvance.Width() + additionalAdvance.Width());
      _initialAdvance.SetHeight(_initialAdvance.Height() + additionalAdvance.Height());
    }

    void Add(text::Glyph glyph, const Font &font, float width, uint32 offsetInString = NoOffset) noexcept
    {
      Add(glyph, font, SizeF(width, 0), offsetInString);
    }

    void Add(text::Glyph glyph, const Font &font, SizeF advance, uint32 offsetInString,
             PointF origin = {}) noexcept
    {
      _fonts.push_back(&font);
      _glyphs.push_back(glyph);
      _advances.push_back(advance);
      _origins.push_back(origin);
      _offsetsInString.push_back(offsetInString);
    }

    void Remove(uint32 location, uint32 length) noexcept
    {
      _fonts.erase(_fonts.begin() + location, _fonts.begin() + location + length);
      _glyphs.erase(_glyphs.begin() + location, _glyphs.begin() + location + length);
      _advances.erase(_advances.begin() + location, _advances.begin() + location + length);
      _origins.erase(_origins.begin() + location, _origins.begin() + location + length);
      _offsetsInString.erase(_offsetsInString.begin() + location,
                             _offsetsInString.begin() + location + length);
    }

    void DeleteGlyphWithoutAffectingSize(uint32 index) noexcept
    {
      MakeGlyphInvisible(index);
      _advances[index] = SizeF {};
    }

    void MakeGlyphInvisible(uint32 index) noexcept
    {
      // GlyphID 0xFFFF is the "deleted glyph" and is supposed to be invisible when rendered.
      _glyphs[index] = DeletedGlyph;
    }

    void Reverse(uint32 from, uint32 length) noexcept
    {
      if (!length)
      {
        return;
      }
      for (uint32 i = from, end = from + length - 1; i < end; ++i, --end)
      {
        Swap(i, end);
      }
    }

    void ExpandAdvance(uint32 index, float width) noexcept
    {
      krys_debug_assert(index < Size());
      auto &lastAdvance = _advances[index];
      lastAdvance.SetWidth(lastAdvance.Width() + width);
    }

    void ExpandAdvanceToLogicalRight(uint32 index, float width) noexcept
    {
      if (index >= Size())
      {
        krys_debug_assert(false);
        return;
      }
      _advances[index].SetWidth(_advances[index].Width() + width);
      _origins[index].SetX(_origins[index].X() + width);
    }

    void Shrink(uint32 truncationPoint) noexcept
    {
      _fonts.resize(truncationPoint);
      _glyphs.resize(truncationPoint);
      _advances.resize(truncationPoint);
      _origins.resize(truncationPoint);
      _offsetsInString.resize(truncationPoint);
    }

    /*
     * This is the unflattened format:
     *
     *                                              X (Paint glyph position)   X (Paint glyph position)   X
     * (Paint glyph position) 7                          7                          7 / / / / (Origin) /
     * (Origin)                 / (Origin) /                          /                          / / / /
     *                X---------------------->X------------------------->X------------------------->X------------------------->X
     * (text position ^)  (Initial advance)            (Advance)                  (Advance) (Advance)
     *
     *
     *
     *
     *
     * And this is what we transform it into:
     *
     *                                        ----->X------------------------->X------------------------->X
     *                                       /               (Advance)                   (Advance)         \
     *                                      /                                                               \
     *                   (Initial advance) / \   (Advance)
     *                  ------------------- ----------------
     *                 / \ X X (text position ^)
     *
     * This is an operation that discards all layout information, and preserves only paint information.
     */
    void Flatten() noexcept
    {
      krys_debug_assert(Size() || _initialAdvance.IsZero());
      if (Size())
      {
        _initialAdvance =
          SizeF(_initialAdvance.Width() + _origins[0].X(), _initialAdvance.Height() + _origins[0].Y());
      }
      for (uint32 i = 0; i < Size(); ++i)
      {
        _advances[i] =
          SizeF(-_origins[i].X() + _advances[i].Width() + (i + 1 < Size() ? _origins[i + 1].X() : 0),
                -_origins[i].Y() + _advances[i].Height() + (i + 1 < Size() ? _origins[i + 1].Y() : 0));
        _origins[i] = PointF {};
      }
    }

    KRYS_NODISCARD bool IsFlattened() const noexcept
    {
      for (uint32 i = 0; i < Size(); ++i)
      {
        if (_origins[i].X() || _origins[i].Y())
        {
          return false;
        }
      }
      return true;
    }

  private:
    void Swap(uint32 index1, uint32 index2) noexcept
    {
      std::swap(_fonts[index1], _fonts[index2]);
      std::swap(_glyphs[index1], _glyphs[index2]);
      std::swap(_advances[index1], _advances[index2]);
      std::swap(_origins[index1], _origins[index2]);
      std::swap(_offsetsInString[index1], _offsetsInString[index2]);
    }
  };
}
