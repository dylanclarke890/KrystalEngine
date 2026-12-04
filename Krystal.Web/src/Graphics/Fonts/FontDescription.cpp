/*
 * Copyright (C) 2007 Nicholas Shanks <contact@nickshanks.com>
 * Copyright (C) 2008-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Graphics/Fonts/FontDescription.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.I18n/Language.hpp"
#include "Krystal.I18n/LocaleToScriptMapping.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief The first Chinese (`zh-`) language the user prefers, or simplified Chinese.
    KRYS_NODISCARD StringAtom PreferredChineseLocale() noexcept
    {
      for (const auto &language : i18n::UserPreferredLanguages())
      {
        if (language.size() >= 3
            && text::IsASCIICaselessEqual(utf8_stringview(language).substr(0, 3), utf8_stringview(u8"zh-")))
        {
          return StringAtom {language};
        }
      }
      return u8"zh-hans";
    }

    /// @brief `PreferredChineseLocale`, found again when the host changes the user's languages.
    const StringAtom &CachedPreferredChineseLocale() noexcept
    {
      static StringAtom locale = null;
      static Maybe<uint32> generation;
      if (generation != i18n::UserPreferredLanguagesGeneration())
      {
        locale = PreferredChineseLocale();
        generation = i18n::UserPreferredLanguagesGeneration();
      }
      return locale;
    }
  }

  FontLocale::FontLocale(StringAtom specified) noexcept
      : _specified(krys::move(specified)), _script(i18n::LocaleToScriptCode(_specified.View()))
  {
    _computed = _script == text::Script::Han ? CachedPreferredChineseLocale() : _specified;
  }
}
