/*
 * Copyright (C) 2005-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Alexey Proskuryakov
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

#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/FallbackFontCache.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDescription.hpp"
#include <cmath>

namespace krys::web
{
  namespace
  {
    constexpr float SmallCapsFontScale = 0.7f;
    constexpr float EmphasisMarkFontScale = 0.5f;

    /// @brief Pixels per design unit of @p instance's face.
    KRYS_NODISCARD float FontUnitScale(const FontInstance &instance) noexcept
    {
      auto *face = instance.Face.get();
      return face && face->UnitsPerEm() ? instance.Size / static_cast<float>(face->UnitsPerEm()) : 0;
    }

    KRYS_NODISCARD text::GlyphOrientation GlyphOrientationFor(FontOrientation orientation) noexcept
    {
      return orientation == FontOrientation::Vertical ? text::GlyphOrientation::Vertical
                                                      : text::GlyphOrientation::Horizontal;
    }

    /// @brief @p instance's metrics, in pixels, apart from the ones measured from glyphs.
    KRYS_NODISCARD FontMetrics ReadFontMetrics(const FontInstance &instance) noexcept
    {
      FontMetrics metrics;
      if (!instance.Size || !instance.Face)
      {
        return metrics;
      }

      const auto &face = *instance.Face;
      const auto faceMetrics = face.Metrics();
      const float scale = FontUnitScale(instance);
      metrics.UnitsPerEm = face.UnitsPerEm();

      // Unhinted, so that the ascent and descent together aren't taller than the line. A negative line gap
      // counts as none, and the spacing it took away is given back.
      metrics.Ascent = faceMetrics.Ascent * scale;
      metrics.Descent = faceMetrics.Descent * scale;
      const float lineGap = faceMetrics.LineGap * scale;
      metrics.LineGap = std::max(lineGap, 0.f);
      metrics.LineSpacing =
        static_cast<float>(std::lround(metrics.Ascent) + std::lround(metrics.Descent) + std::lround(lineGap))
        - std::min(lineGap, 0.f);

      // The position is the underline's top edge, so its middle is half a thickness further down.
      metrics.UnderlinePosition =
        -(faceMetrics.UnderlinePosition + faceMetrics.UnderlineThickness / 2.f) * scale;
      metrics.UnderlineThickness = faceMetrics.UnderlineThickness * scale;

      // Without the OS/2 table's heights, measure a letter that has the height.
      auto measuredHeight = [&](Maybe<float> fromTable, char32 letter)
      {
        if (fromTable && *fromTable)
        {
          return *fromTable * scale;
        }
        const auto bounds = face.GlyphBounds(face.GlyphIndex(letter));
        return bounds ? bounds->Height() * scale : 0.f;
      };
      metrics.CapHeight = measuredHeight(faceMetrics.CapHeight, U'T');
      metrics.XHeight = measuredHeight(faceMetrics.XHeight, U'x');
      return metrics;
    }

    /// @brief Where @p codePoint's answer goes in `Font::_supportsCodePoint`, for the characters the glyph
    /// pages don't map as the face does: controls and formatting characters.
    KRYS_NODISCARD Maybe<uint32> RememberedCodePointIndex(char32 codePoint) noexcept
    {
      if (codePoint < 0x20)
      {
        return codePoint;
      }
      if (codePoint >= 0x7F && codePoint < 0xA0)
      {
        return codePoint - 0x7F + 0x20;
      }
      switch (codePoint)
      {
        case text::SoftHyphen:                 return 0x41;
        case text::NewlineCharacter:           return 0x42;
        case text::TabCharacter:               return 0x43;
        case text::NoBreakSpace:               return 0x44;
        case text::NarrowNoBreakSpace:         return 0x45;
        case text::LeftToRightMark:            return 0x46;
        case text::RightToLeftMark:            return 0x47;
        case text::LeftToRightEmbed:           return 0x48;
        case text::RightToLeftEmbed:           return 0x49;
        case text::LeftToRightOverride:        return 0x4A;
        case text::RightToLeftOverride:        return 0x4B;
        case text::LeftToRightIsolate:         return 0x4C;
        case text::RightToLeftIsolate:         return 0x4D;
        case text::ZeroWidthNonJoiner:         return 0x4E;
        case text::ZeroWidthJoiner:            return 0x4F;
        case text::PopDirectionalFormatting:   return 0x50;
        case text::PopDirectionalIsolate:      return 0x51;
        case text::FirstStrongIsolate:         return 0x52;
        case text::ObjectReplacementCharacter: return 0x53;
        case text::ZeroWidthNoBreakSpace:      return 0x54;
        default:                               return null;
      }
    }
  }

  Ref<Font> Font::Create(const FontInstance &instance, FontOptions options) noexcept
  {
    return AdoptRef(*new Font(instance, options));
  }

  Font::Font(const FontInstance &instance, FontOptions options) noexcept
      : _instance(instance), _options(options), _metrics(ReadFontMetrics(instance)),
        _isFixedPitch(instance.IsFixedPitch())
  {
    // The space is what a glyph without an advance is measured as, so it's measured first.
    _spaceGlyph = GlyphForCharacter(text::Space);
    _spaceWidth = MeasureGlyphWidth(_instance.Face ? _instance.Face->GlyphIndex(text::Space) : 0);

    // A face that draws the zero width space with its space glyph has no zero width space of its own.
    _zeroWidthSpaceGlyph = GlyphForCharacter(text::ZeroWidthSpace);
    if (_zeroWidthSpaceGlyph == _spaceGlyph)
    {
      _zeroWidthSpaceGlyph = 0;
    }

    // `ch` is the advance of `0`, and `ic` that of 水, or 1em without one.
    // https://drafts.csswg.org/css-values-4/#ic
    if (auto zero = GlyphForCharacter(U'0'))
    {
      _metrics.ZeroWidth = WidthForGlyph(zero);
    }
    _metrics.IdeogramWidth = GetGlyphPage(GlyphPage::PageNumberForCodePoint(text::CjkWater))
                               ? WidthForGlyph(GlyphForCharacter(text::CjkWater))
                               : _instance.Size;

    _avgCharWidth = _metrics.ZeroWidth.value_or(0);
    if (_avgCharWidth <= 0)
    {
      _avgCharWidth = _metrics.XHeight.value_or(0);
    }
    _maxCharWidth = std::max(_avgCharWidth, _metrics.Ascent);
    // FIXME: Vertical metrics for vertical text (OpenTypeVerticalData), once there's vertical text layout.
  }

  Font::~Font() noexcept
  {
    FallbackFontCache::Singleton().Remove(this);
  }

  utf8_string Font::Description() const noexcept
  {
    return _options.Origin == FontOrigin::Remote ? utf8_string {u8"[custom font]"} : _instance.Description();
  }

#pragma region Glyphs

  const GlyphPage *Font::GetGlyphPage(uint32 pageNumber) const noexcept
  {
    auto [it, isNew] = _glyphPages.try_emplace(pageNumber, nullptr);
    if (isNew)
    {
      Array<char32, GlyphPage::Size> codePoints;
      const char32 first = GlyphPage::StartingCodePointInPageNumber(pageNumber);
      for (uint32 i = 0; i < GlyphPage::Size; ++i)
      {
        codePoints[i] = first + i;
      }
      // A page the face has none of stays null, so the next font is asked.
      Ref page = GlyphPage::Create(*this);
      if (page->Fill(Span<const char32>(codePoints.data(), codePoints.size())))
      {
        it->second = krys::move(page);
      }
    }
    return it->second.get();
  }

  text::Glyph Font::GlyphForCharacter(char32 character) const noexcept
  {
    const auto *page = GetGlyphPage(GlyphPage::PageNumberForCodePoint(character));
    return page ? page->GlyphForCharacter(character) : text::Glyph {0};
  }

  GlyphData Font::GlyphDataForCharacter(char32 character) const noexcept
  {
    const auto *page = GetGlyphPage(GlyphPage::PageNumberForCodePoint(character));
    return page ? page->GlyphDataForCharacter(character) : GlyphData();
  }

  bool Font::SupportsCodePoint(char32 character) const noexcept
  {
    // The glyph pages draw controls and default ignorable characters the face lacks as zero width spaces,
    // so for those the face is asked (once).
    if (auto index = RememberedCodePointIndex(character))
    {
      auto &supported = _supportsCodePoint[*index];
      if (!supported)
      {
        supported = FaceSupportsCodePoint(character);
      }
      return *supported;
    }
    return GlyphForCharacter(character);
  }

  bool Font::FaceSupportsCodePoint(char32 character, Maybe<char32> variation) const noexcept
  {
    auto *face = _instance.Face.get();
    if (!face)
    {
      return false;
    }
    return variation ? !!face->GlyphIndex(character, *variation) : !!face->GlyphIndex(character);
  }

  bool Font::CanRenderCombiningCharacterSequence(utf8_stringview text) const noexcept
  {
    for (text::CodePointIterator it {text}; !it.AtEnd();)
    {
      const char32 codePoint = *it;
      ++it;
      if (!it.AtEnd() && text::IsVariationSelector(*it))
      {
        // A face without the sequence can still draw its characters one by one.
        const char32 selector = *it;
        ++it;
        if (!FaceSupportsCodePoint(codePoint, selector)
            && (!SupportsCodePoint(codePoint) || !SupportsCodePoint(selector)))
        {
          return false;
        }
        continue;
      }
      if (!SupportsCodePoint(codePoint))
      {
        return false;
      }
    }
    return true;
  }

  float Font::WidthForGlyph(text::Glyph glyph) const noexcept
  {
    // An interstitial font's zero width space glyph can be drawn for other characters too, so it keeps its
    // advance.
    if (IsZeroWidthSpaceGlyph(glyph) && !IsInterstitial())
    {
      return 0;
    }
    auto [it, isNew] = _widths.try_emplace(glyph, 0.f);
    if (isNew)
    {
      it->second = MeasureGlyphWidth(glyph);
    }
    return it->second;
  }

  RectF Font::BoundsForGlyph(text::Glyph glyph) const noexcept
  {
    if (IsZeroWidthSpaceGlyph(glyph))
    {
      return RectF();
    }
    auto [it, isNew] = _bounds.try_emplace(glyph);
    if (isNew)
    {
      it->second = MeasureGlyphBounds(glyph);
    }
    return it->second;
  }

  Path Font::PathForGlyph(text::Glyph glyph) const noexcept
  {
    auto [it, isNew] = _paths.try_emplace(glyph);
    if (isNew)
    {
      it->second = MeasureGlyphPath(glyph);
    }
    return it->second;
  }

  float Font::MeasureGlyphWidth(text::Glyph glyph) const noexcept
  {
    if (!_instance.Size || !_instance.Face)
    {
      return 0;
    }
    // Synthetic bold emboldens the glyphs as they're drawn but keeps their advances, as Chrome does. A glyph
    // without an advance is as wide as a space.
    const auto advance = _instance.Face->GlyphAdvance(glyph, GlyphOrientationFor(_instance.Orientation));
    const float width = advance ? *advance * FontUnitScale(_instance) : 0;
    return width ? width : _spaceWidth;
  }

  RectF Font::MeasureGlyphBounds(text::Glyph glyph) const noexcept
  {
    if (!_instance.Size || !_instance.Face)
    {
      return RectF();
    }
    const auto bounds = _instance.Face->GlyphBounds(glyph, _instance.Synthetic);
    if (!bounds)
    {
      return RectF();
    }
    // Font units have y pointing up.
    const float scale = FontUnitScale(_instance);
    const auto upright =
      RectF(bounds->X() * scale, -bounds->Y() * scale, bounds->Width() * scale, bounds->Height() * scale);
    if (_instance.Orientation == FontOrientation::Horizontal)
    {
      return upright;
    }
    // The line runs down the glyph, its over side on the right.
    const auto origin = UprightGlyphOrigin(glyph);
    return RectF(origin.Y() + upright.Y(), -(origin.X() + upright.MaxX()), upright.Height(), upright.Width());
  }

  PointF Font::UprightGlyphOrigin(text::Glyph glyph) const noexcept
  {
    if (!_instance.Face)
    {
      return PointF();
    }
    const float scale = FontUnitScale(_instance);
    const auto origin = _instance.Face->VerticalOrigin(glyph).value_or(PointF());
    const float middle = (_metrics.Ascent - _metrics.Descent) / 2;
    return PointF(middle - origin.X() * scale, origin.Y() * scale);
  }

  Path Font::MeasureGlyphPath(text::Glyph glyph) const noexcept
  {
    if (!_instance.Size || !_instance.Face)
    {
      return Path();
    }
    return Path::FromPaintPath(_instance.Face->GlyphOutline(glyph, _instance.Size, _instance.Synthetic));
  }

  RefPtr<Font> Font::FallbackFontForCharacterCluster(utf8_stringview characterCluster,
                                                     const FontDescription &description,
                                                     ResolvedEmojiPolicy resolvedEmojiPolicy) const noexcept
  {
    return FallbackFontCache::Singleton().FallbackFontForCharacterCluster(this, characterCluster, description,
                                                                          resolvedEmojiPolicy);
  }

  const OpenTypeMathData *Font::MathData() const noexcept
  {
    if (IsInterstitial())
    {
      return nullptr;
    }
    if (!_mathData)
    {
      auto mathData = OpenTypeMathData::Create(_instance);
      _mathData = mathData->HasMathData() ? RefPtr<OpenTypeMathData>(krys::move(mathData)) : nullptr;
    }
    return _mathData->get();
  }

#pragma endregion

#pragma region Derived fonts

  template <typename TMake>
  const Font &Font::DerivedFont(Derived kind, TMake make) const noexcept
  {
    auto &font = _derived[static_cast<uint32>(kind)];
    if (!font)
    {
      font = make();
      krys_debug_assert(font.get() != this);
    }
    return *font;
  }

  Ref<Font> Font::CreateScaledFont(const FontDescription &description, float scale) const noexcept
  {
    krys_debug_assert(_instance.Face);
    return Create({.Face = _instance.Face,
                   .Size = scale * _instance.Size,
                   .Synthetic = _instance.Synthetic,
                   .Orientation = description.Orientation},
                  {.Origin = _options.Origin});
  }

  const Font *Font::VariantFont(const FontDescription &description, FontVariant variant) const noexcept
  {
    switch (variant)
    {
      case SmallCapsVariant:       return SmallCapsFont(description);
      case EmphasisMarkVariant:    return EmphasisMarkFont(description);
      case BrokenIdeographVariant: return &BrokenIdeographFont();
      case AutoVariant:
      case NormalVariant:          break;
    }
    krys_debug_assert_msg(false, "a variant font is only asked for a variant");
    return this;
  }

  const Font *Font::SmallCapsFont(const FontDescription &description) const noexcept
  {
    return &DerivedFont(Derived::SmallCaps,
                        [&] { return CreateScaledFont(description, SmallCapsFontScale); });
  }

  const Font *Font::EmphasisMarkFont(const FontDescription &description) const noexcept
  {
    return &DerivedFont(Derived::EmphasisMark,
                        [&] { return CreateScaledFont(description, EmphasisMarkFontScale); });
  }

  const Font &Font::BrokenIdeographFont() const noexcept
  {
    return DerivedFont(Derived::BrokenIdeograph,
                       [&] { return Create(_instance, {.Origin = _options.Origin}); });
  }

  const Font &Font::VerticalRightOrientationFont() const noexcept
  {
    return DerivedFont(Derived::VerticalRight,
                       [&]
                       {
                         auto sideways = _instance;
                         sideways.Orientation = FontOrientation::Horizontal;
                         return Create(sideways, {.Origin = _options.Origin, .IsOrientationFallback = true});
                       });
  }

  const Font &Font::UprightOrientationFont() const noexcept
  {
    return DerivedFont(
      Derived::Upright,
      [&] { return Create(_instance, {.Origin = _options.Origin, .IsOrientationFallback = true}); });
  }

  const Font &Font::InvisibleFont() const noexcept
  {
    return DerivedFont(Derived::Invisible,
                       [&]
                       {
                         return Create(_instance, {.Origin = _options.Origin,
                                                   .IsInterstitial = true,
                                                   .Visibility = FontVisibility::Invisible});
                       });
  }

  bool Font::VariantCapsSupportedForSynthesis(FontVariantCaps caps) noexcept
  {
    switch (caps)
    {
      case FontVariantCaps::Small:
      case FontVariantCaps::Petite:
      case FontVariantCaps::AllSmall:
      case FontVariantCaps::AllPetite: return false;
      default:                         return true;
    }
  }

#pragma endregion

  bool GlyphPage::Fill(Span<const char32> codePoints) noexcept
  {
    auto *face = GetFont().Instance().Face.get();
    if (!face)
    {
      return false;
    }

    Maybe<text::Glyph> zeroWidthSpace;
    bool haveGlyphs = false;
    for (uint32 i = 0; i < GlyphPage::Size && i < codePoints.size(); ++i)
    {
      const char32 character = codePoints[i];
      auto glyph = face->GlyphIndex(TreatAsSpace(character) ? text::Space : character);
      // Default ignorable and control characters the face lacks are drawn as nothing.
      if (!glyph && (text::IsDefaultIgnorableCodePoint(character) || text::IsControlCharacter(character)))
      {
        if (!zeroWidthSpace)
        {
          zeroWidthSpace = face->GlyphIndex(text::ZeroWidthSpace);
        }
        glyph = *zeroWidthSpace;
      }
      // FIXME: Tell colour glyphs from outlines (ColorGlyphType::Color), for emoji drawn in text.
      SetGlyphForIndex(i, glyph, ColorGlyphType::Outline);
      haveGlyphs |= glyph != 0;
    }
    return haveGlyphs;
  }
}
