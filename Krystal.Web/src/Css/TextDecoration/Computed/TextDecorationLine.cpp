/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/TextDecoration/Computed/TextDecorationLine.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::computed
{
  uint8 TextDecorationLine::AddOrReplaceIfNotNone(const TextDecorationLine &value) noexcept
  {
    value.SwitchOn([&](keywords::None) {}, [&](keywords::SpellingError) { SetSpellingError(); },
                   [&](keywords::GrammarError) { SetGrammarError(); },
                   [&](const EnumSet<TextDecorationLine::Flag> &newValue) { SetFlags(newValue); });
    return _packed;
  }
}

namespace krys::web::css::traits
{
  computed::TextDecorationLine
    ToComputed<computed::TextDecorationLine>::operator()(const specified::TextDecorationLine &value) noexcept
  {
    using Flag = computed::TextDecorationLine::Flag;
    return krys::SwitchOn(
      value.Value,
      [](const specified::TextDecorationLineKeywords &combination) -> computed::TextDecorationLine
      {
        EnumSet<Flag> flags;
        if (combination.Get<keywords::Underline>())
        {
          flags.Add(Flag::Underline);
        }
        if (combination.Get<keywords::Overline>())
        {
          flags.Add(Flag::Overline);
        }
        if (combination.Get<keywords::LineThrough>())
        {
          flags.Add(Flag::LineThrough);
        }
        if (combination.Get<keywords::Blink>())
        {
          flags.Add(Flag::Blink);
        }
        return flags;
      },
      [](auto keyword) -> computed::TextDecorationLine { return keyword; });
  }

  void Serialise<EnumSet<computed::TextDecorationLine::Flag>>::operator()(
    StringBuilder &builder, const EnumSet<computed::TextDecorationLine::Flag> &value) noexcept
  {
    krys_debug_assert(!value.empty());

    bool needsSpace = false;
    auto appendOption = [&](computed::TextDecorationLine::Flag option, KeywordId keywordId)
    {
      if (value.contains(option))
      {
        if (needsSpace)
        {
          builder.Append(u8' ');
        }
        builder.Append(ToLower(keywordId));
        needsSpace = true;
      }
    };
    appendOption(computed::TextDecorationLine::Flag::Underline, KeywordId::Underline);
    appendOption(computed::TextDecorationLine::Flag::Overline, KeywordId::Overline);
    appendOption(computed::TextDecorationLine::Flag::LineThrough, KeywordId::LineThrough);
    // Blink value is ignored for rendering but not for the computed value.
    appendOption(computed::TextDecorationLine::Flag::Blink, KeywordId::Blink);
  }
}
