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

#include "Krystal.Web/Graphics/Fonts/FallbackFontCache.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCache.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDescription.hpp"

namespace krys::web
{
  size_t CharacterFallbackMapKeyHash::operator()(const CharacterFallbackMapKey &key) const noexcept
  {
    return CombineFastHashes(key.Locale.View(), key.String, static_cast<uint8>(key.ResolvedEmojiPolicy));
  }

  FallbackFontCache &FallbackFontCache::Singleton() noexcept
  {
    return FontCache::Singleton().GetFallbackFontCache();
  }

  static void AppendCodePoint(utf8_string &string, char32 codePoint) noexcept
  {
    char8 buffer[text::MaxUTF8SequenceLength];
    string.append(buffer, text::EncodeUTF8(codePoint, buffer));
  }

  RefPtr<Font>
    FallbackFontCache::FallbackFontForCharacterCluster(const Font *font, utf8_stringview characterCluster,
                                                       const FontDescription &description,
                                                       web::ResolvedEmojiPolicy resolvedEmojiPolicy) noexcept
  {
    auto &characterMap = _characterFallbackMaps[font];

    auto key = CharacterFallbackMapKey {description.Locale.Computed(), utf8_string {characterCluster},
                                        resolvedEmojiPolicy};
    if (auto it = characterMap.find(key); it != characterMap.end())
    {
      return ShareRefPtr(it->second);
    }

    utf8_string normalized;
    for (text::CodePointIterator it {characterCluster}; !it.AtEnd(); ++it)
    {
      AppendCodePoint(normalized, FontCascade::NormalizeSpaces(*it));
    }

    // The emoji policy goes to the font cache as a variation selector after the cluster.
    switch (resolvedEmojiPolicy)
    {
      case ResolvedEmojiPolicy::NoPreference: break;
      case ResolvedEmojiPolicy::RequireText:  AppendCodePoint(normalized, text::TextVariationSelector); break;
      case ResolvedEmojiPolicy::RequireEmoji:
        AppendCodePoint(normalized, text::EmojiVariationSelector);
        break;
    }

    RefPtr<Font> fallbackFont = FontCache::Singleton().FallbackForCharacterCluster(
      description, FontCache::PreferColoredFont::No, normalized);
    if (fallbackFont)
    {
      fallbackFont->SetIsUsedInFallbackFontCache();
    }
    characterMap.emplace(krys::move(key), fallbackFont.get());
    return fallbackFont;
  }

  void FallbackFontCache::Remove(Font *font) noexcept
  {
    _characterFallbackMaps.erase(font);

    if (!font->IsUsedInFallbackFontCache())
    {
      return;
    }

    for (auto &[owner, characterMap] : _characterFallbackMaps)
    {
      std::erase_if(characterMap, [&](auto &entry) { return entry.second == font; });
    }
  }
}
