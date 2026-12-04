/*
 * Copyright (C) 2006-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2014 Google Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeFonts.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Web/Css/Modules/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCache.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSelector.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    /// @brief The glyph vertical text draws a character other than an ideograph with, given @p data from a
    /// vertical font. Upright characters take the upright font's glyph and sideways ones the horizontal
    /// glyph rotated, unless the face has a glyph of its own for the orientation.
    KRYS_NODISCARD GlyphData GlyphDataForNonIdeographInVerticalText(char32 character,
                                                                    NonCJKGlyphOrientation orientation,
                                                                    const GlyphData &data) noexcept
    {
      // With synthetic oblique, the horizontal glyph is always used, so that vertical fonts that aren't
      // orientation fallbacks draw only ideographs, and the slant comes out right.
      const bool syntheticOblique = data.Font->Instance().Synthetic.Oblique;
      if (orientation == NonCJKGlyphOrientation::Upright || IsUprightInMixedOrientation(character))
      {
        const auto upright = data.Font->UprightOrientationFont().GlyphDataForCharacter(character);
        if (data.Glyph == upright.Glyph && !syntheticOblique)
        {
          return data;
        }
        return upright.Font ? upright : data;
      }
      const auto sideways = data.Font->VerticalRightOrientationFont().GlyphDataForCharacter(character);
      // A different glyph is one the face rotated itself.
      if (data.Glyph != sideways.Glyph && !syntheticOblique)
      {
        return data;
      }
      return sideways.Font ? sideways : data;
    }

    /// @brief Starts loading the families' `data:` URL web fonts, which fonts split in two (each half of
    /// the alphabet a family) use, so the halves arrive close together.
    void StartLoadingDataUrlFonts(const FontCascadeDescription &description,
                                  FontSelector *fontSelector) noexcept
    {
      if (fontSelector)
      {
        for (const auto &family : description.Families)
        {
          fontSelector->OpportunisticallyStartFontDataUrlLoading(description, family);
        }
      }
    }

    /// @brief The page of glyphs for @p pageNumber from the font covering all of it in @p ranges, or null if
    /// fonts differ across the page, it's a vertical font, or none is loaded. A font standing in for a
    /// loading web font gives way to the next, made invisible if the stand-in is.
    KRYS_NODISCARD RefPtr<GlyphPage> FontPageForRanges(uint32 pageNumber, const FontRanges &ranges) noexcept
    {
      const char32 first = GlyphPage::StartingCodePointInPageNumber(pageNumber);
      const char32 last = first + GlyphPage::Size - 1;
      auto policy = ExternalResourceDownloadPolicy::Allow;
      Maybe<FontVisibility> standInVisibility;
      const Font *font = nullptr;
      for (uint32 i = 0; i < ranges.Size(); ++i)
      {
        const auto &range = ranges.RangeAt(i);
        if (range.From() > first || last > range.To())
        {
          break;
        }
        font = range.GetFont(policy);
        if (!font)
        {
          continue;
        }
        if (!font->IsInterstitial())
        {
          break;
        }
        if (!standInVisibility)
        {
          standInVisibility = font->GetVisibility();
        }
        font = nullptr;
        policy = ExternalResourceDownloadPolicy::Forbid;
      }
      if (!font || font->Instance().Orientation == FontOrientation::Vertical)
      {
        return nullptr;
      }
      if (standInVisibility == FontVisibility::Invisible && font->GetVisibility() == FontVisibility::Visible)
      {
        font = &font->InvisibleFont();
      }
      return ShareRefPtr(const_cast<GlyphPage *>(font->GetGlyphPage(pageNumber)));
    }
  }

  FontCascadeFonts::FontCascadeFonts() noexcept : _generation(FontCache::Singleton().Generation())
  {
  }

  FontCascadeFonts::~FontCascadeFonts() noexcept = default;

#pragma region Ranges

  FontRanges FontCascadeFonts::NextFamilyRanges(const FontCascadeDescription &description,
                                                FontSelector *fontSelector) noexcept
  {
    while (_sourcesUsed < description.Families.size())
    {
      const auto &family = description.Families[_sourcesUsed++];
      if (family == null)
      {
        continue;
      }
      // Web fonts first, then the fonts the font cache has.
      if (fontSelector)
      {
        if (auto ranges = fontSelector->FontRangesForFamily(description, family); !ranges.IsNull())
        {
          return ranges;
        }
      }
      if (auto font = FontCache::Singleton().FontForFamily(description, family))
      {
        return FontRanges(krys::move(font));
      }
    }
    return {};
  }

  const FontRanges &FontCascadeFonts::RangesAt(const FontCascadeDescription &description,
                                               FontSelector *fontSelector, uint32 index) noexcept
  {
    if (index < _ranges.size())
    {
      return _ranges[index];
    }
    krys_debug_assert(index == _ranges.size());
    krys_debug_assert(FontCache::Singleton().Generation() == _generation);

    auto ranges = NextFamilyRanges(description, fontSelector);
    if (ranges.IsNull() && !index)
    {
      // The primary font has to come from somewhere.
      if (fontSelector)
      {
        ranges =
          fontSelector->FontRangesForFamily(description, css::generic_font_family_names::StandardFamily());
      }
      if (ranges.IsNull())
      {
        ranges = FontRanges(FontCache::Singleton().LastResortFallbackFont(description));
      }
    }
    else if (ranges.IsNull() && fontSelector)
    {
      // After the families, the font selector's fallback fonts.
      const uint32 fallbackIndex = _sourcesUsed - static_cast<uint32>(description.Families.size());
      if (fallbackIndex < fontSelector->FallbackFontCount())
      {
        ++_sourcesUsed;
        ranges = FontRanges(fontSelector->FallbackFontAt(description, fallbackIndex));
      }
    }
    _ranges.push_back(krys::move(ranges));
    return _ranges.back();
  }

  const Font &FontCascadeFonts::PrimaryFont(const FontCascadeDescription &description,
                                            FontSelector *fontSelector) noexcept
  {
    if (_primaryFont)
    {
      return *_primaryFont;
    }
    const auto &first = RangesAt(description, fontSelector, 0);
    _primaryFont = first.GlyphDataForCharacter(U' ', ExternalResourceDownloadPolicy::Allow).Font;
    if (!_primaryFont)
    {
      _primaryFont = CreateWeakPtr(first.RangeAt(0).GetFont(ExternalResourceDownloadPolicy::Allow));
    }
    else if (_primaryFont->IsInterstitial())
    {
      // While the first family's web font loads, the first font that's loaded has the metrics.
      for (uint32 index = 1;; ++index)
      {
        const auto &ranges = RangesAt(description, fontSelector, index);
        if (ranges.IsNull())
        {
          break;
        }
        auto font = ranges.GlyphDataForCharacter(U' ', ExternalResourceDownloadPolicy::Forbid).Font;
        if (font && !font->IsInterstitial())
        {
          _primaryFont = krys::move(font);
          break;
        }
      }
    }
    krys_debug_assert(_primaryFont);
    return *_primaryFont;
  }

  bool FontCascadeFonts::IsFixedPitch(const FontCascadeDescription &description,
                                      FontSelector *fontSelector) noexcept
  {
    if (!_isFixedPitch)
    {
      const auto &first = RangesAt(description, fontSelector, 0);
      _isFixedPitch = first.Size() == 1 && first.FontForFirstRange().IsFixedPitch();
    }
    return *_isFixedPitch;
  }

  bool FontCascadeFonts::IsLoadingCustomFonts() const noexcept
  {
    return std::ranges::any_of(_ranges, [](const FontRanges &ranges) { return ranges.IsLoading(); });
  }

#pragma endregion

#pragma region Glyphs

  GlyphData FontCascadeFonts::GlyphDataForCharacter(char32 character,
                                                    const FontCascadeDescription &description,
                                                    FontSelector *fontSelector, FontVariant variant,
                                                    ResolvedEmojiPolicy resolvedEmojiPolicy) noexcept
  {
    krys_debug_assert(variant != AutoVariant);
    if (variant != NormalVariant)
    {
      return GlyphDataForVariant(character, description, fontSelector, variant, resolvedEmojiPolicy);
    }

    const uint32 pageNumber = GlyphPage::PageNumberForCodePoint(character);
    const uint32 index = GlyphPage::IndexForCodePoint(character);
    auto [it, isNew] = _pages[ToUnderlying(resolvedEmojiPolicy)].try_emplace(pageNumber);
    auto &page = it->second;
    if (isNew)
    {
      // A page starts as the page of the font that covers it, if one does.
      page.FontPage = FontPageForRanges(pageNumber, RangesAt(description, fontSelector, 0));
    }

    if (page.Mixed)
    {
      if (const auto &data = (*page.Mixed)[index]; data.IsValid())
      {
        return data;
      }
    }
    else if (page.FontPage)
    {
      if (auto data = page.FontPage->GlyphDataForCharacter(character); data.IsValid())
      {
        return data;
      }
    }

    // The character needs a glyph from elsewhere, so the page keeps each character's glyph itself.
    auto data = GlyphDataForVariant(character, description, fontSelector, variant, resolvedEmojiPolicy);
    if (!page.Mixed)
    {
      page.Mixed = CreateUnique<Array<GlyphData, GlyphPage::Size>>();
      if (page.FontPage)
      {
        for (uint32 i = 0; i < GlyphPage::Size; ++i)
        {
          (*page.Mixed)[i] = page.FontPage->GlyphDataForIndex(i);
        }
        page.FontPage = nullptr;
      }
    }
    (*page.Mixed)[index] = data;
    return data;
  }

  GlyphData FontCascadeFonts::GlyphDataForVariant(char32 character, const FontCascadeDescription &description,
                                                  FontSelector *fontSelector, FontVariant variant,
                                                  ResolvedEmojiPolicy resolvedEmojiPolicy,
                                                  uint32 firstIndex) noexcept
  {
    StartLoadingDataUrlFonts(description, fontSelector);

    // Fonts standing in for loading web fonts are passed over, but the first one's glyph is kept in case no
    // loaded font has the character, and later fonts take its visibility.
    auto policy = ExternalResourceDownloadPolicy::Allow;
    Maybe<FontVisibility> standInVisibility;
    GlyphData standInGlyph;
    for (uint32 index = firstIndex;; ++index)
    {
      const auto &ranges = RangesAt(description, fontSelector, index);
      if (ranges.IsNull())
      {
        break;
      }
      auto data = ranges.GlyphDataForCharacter(character, policy);
      if (!data.IsValid())
      {
        continue;
      }
      if (data.Font->IsInterstitial())
      {
        policy = ExternalResourceDownloadPolicy::Forbid;
        if (!standInVisibility)
        {
          standInVisibility = data.Font->GetVisibility();
        }
        if (!standInGlyph.IsValid() && data.Glyph)
        {
          standInGlyph = data;
        }
        continue;
      }
      if (standInVisibility == FontVisibility::Invisible
          && data.Font->GetVisibility() == FontVisibility::Visible)
      {
        data.Font = CreateWeakPtr(&data.Font->InvisibleFont());
      }

      if (variant != NormalVariant)
      {
        // Without the variant's font, the character is drawn unchanged.
        if (const Font *variantFont = data.Font->VariantFont(description, variant))
        {
          return variantFont->GlyphDataForCharacter(character);
        }
        return data;
      }
      if (data.Font->Instance().Orientation == FontOrientation::Vertical
          && !data.Font->IsTextOrientationFallback())
      {
        if (!IsCJKIdeographOrSymbol(character))
        {
          return GlyphDataForNonIdeographInVerticalText(character, description.NonCJKOrientation, data);
        }
        // Without vertical glyphs, ideographs take the broken ideograph font, which keeps them square.
        return GlyphDataForVariant(character, description, fontSelector, BrokenIdeographVariant,
                                   resolvedEmojiPolicy, index);
      }
      return data;
    }

    if (standInGlyph.IsValid())
    {
      return standInGlyph;
    }

    // https://drafts.csswg.org/css-fonts-4/#char-handling-issues
    // "If a given character is a Private-Use Area Unicode codepoint, user agents must only match font
    // families named in the font-family list that are not generic families. If none of the families named in
    // the font-family list contain a glyph for that codepoint, user agents must display some form of missing
    // glyph symbol for that character rather than attempting installed font fallback for that codepoint."
    if (text::IsPrivateUseAreaCharacter(character))
    {
      return {0, &PrimaryFont(description, fontSelector)}; // Glyph 0 is the face's .notdef.
    }

    return GlyphDataFromFallbackFont(character, description, fontSelector, variant, resolvedEmojiPolicy,
                                     standInVisibility == FontVisibility::Invisible);
  }

  GlyphData FontCascadeFonts::GlyphDataFromFallbackFont(char32 character,
                                                        const FontCascadeDescription &description,
                                                        FontSelector *fontSelector, FontVariant variant,
                                                        ResolvedEmojiPolicy resolvedEmojiPolicy,
                                                        bool invisible) noexcept
  {
    // Fallback starts from the first loaded font, as its face's family informs the choice.
    RefPtr<const Font> base;
    for (uint32 index = 0; !base; ++index)
    {
      const auto &ranges = RangesAt(description, fontSelector, index);
      if (ranges.IsNull())
      {
        break;
      }
      const Font *font =
        ranges.GlyphDataForCharacter(character, ExternalResourceDownloadPolicy::Forbid).Font.get();
      if (!font)
      {
        font = &ranges.FontForFirstRange();
      }
      if (!font->IsInterstitial())
      {
        base = ShareRefPtr(font);
      }
    }
    if (!base)
    {
      base = ShareRefPtr(&RangesAt(description, fontSelector, 0).FontForFirstRange());
    }

    char8 cluster[text::MaxUTF8SequenceLength];
    const auto length = text::EncodeUTF8(character, cluster);
    auto fallback = base->FallbackFontForCharacterCluster(
      utf8_stringview {cluster, static_cast<size_t>(length)}, description, resolvedEmojiPolicy);
    if (!fallback)
    {
      return GlyphData();
    }
    if (invisible)
    {
      fallback = ShareRefPtr(const_cast<Font *>(&fallback->InvisibleFont()));
    }

    // FIXME: Vertical glyphs (the face's vhea and vmtx tables), once there's vertical text layout; until then
    // ideographs in vertical text use the broken ideograph font.
    if (fallback->Instance().Orientation == FontOrientation::Vertical && IsCJKIdeographOrSymbol(character))
    {
      variant = BrokenIdeographVariant;
    }

    auto data = variant == NormalVariant
                  ? fallback->GlyphDataForCharacter(character)
                  : fallback->VariantFont(description, variant)->GlyphDataForCharacter(character);
    if (variant == NormalVariant && data.Font
        && data.Font->Instance().Orientation == FontOrientation::Vertical
        && !data.Font->IsTextOrientationFallback() && !IsCJKIdeographOrSymbol(character))
    {
      data = GlyphDataForNonIdeographInVerticalText(character, description.NonCJKOrientation, data);
    }

    if (data.IsValid())
    {
      _fallbackFonts.insert(krys::move(fallback));
    }
    return data;
  }

  void FontCascadeFonts::PruneFallbacks() noexcept
  {
    if (_fallbackFonts.empty())
    {
      return;
    }
    // Only pages holding their own glyphs can refer to fallback fonts.
    for (auto &pages : _pages)
    {
      std::erase_if(pages, [](const auto &entry) { return entry.second.Mixed != nullptr; });
    }
    _fallbackFonts.clear();
  }

#pragma endregion
}
