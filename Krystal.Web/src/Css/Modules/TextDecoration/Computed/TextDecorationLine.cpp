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

#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationLine.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValuePool.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  uint8 TextDecorationLine::AddOrReplaceIfNotNone(const TextDecorationLine &value) noexcept
  {
    value.SwitchOn([&](css::keywords::None) {}, [&](css::keywords::SpellingError) { SetSpellingError(); },
                   [&](css::keywords::GrammarError) { SetGrammarError(); },
                   [&](const EnumSet<TextDecorationLine::Flag> &newValue) { SetFlags(newValue); });
    return _packed;
  }
}

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::TextDecorationLine
    CSSValueConversion<css::computed::TextDecorationLine>::operator()(BuilderState &state,
                                                                      const css::Value &value) noexcept
  {
    using Flag = css::computed::TextDecorationLine::Flag;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::TextDecorationLine>>(state, value);
    if (!typed)
    {
      return css::keywords::None {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](const css::specified::TextDecorationLineKeywords &combination) -> css::computed::TextDecorationLine
      {
        EnumSet<Flag> flags;
        if (combination.Underline)
        {
          flags.Add(Flag::Underline);
        }
        if (combination.Overline)
        {
          flags.Add(Flag::Overline);
        }
        if (combination.LineThrough)
        {
          flags.Add(Flag::LineThrough);
        }
        if (combination.Blink)
        {
          flags.Add(Flag::Blink);
        }
        return flags;
      },
      [](auto keyword) -> css::computed::TextDecorationLine { return keyword; });
  }

  Ref<css::Value> CSSValueCreation<css::computed::TextDecorationLine>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::TextDecorationLine &value) noexcept
  {
    using Flag = css::computed::TextDecorationLine::Flag;
    using css::specified::TextDecorationLine;
    auto specified = value.SwitchOn(
      [](const EnumSet<Flag> &flags) -> TextDecorationLine
      {
        css::specified::TextDecorationLineKeywords combination;
        if (flags.contains(Flag::Underline))
        {
          combination.Underline = css::keywords::Underline {};
        }
        if (flags.contains(Flag::Overline))
        {
          combination.Overline = css::keywords::Overline {};
        }
        if (flags.contains(Flag::LineThrough))
        {
          combination.LineThrough = css::keywords::LineThrough {};
        }
        if (flags.contains(Flag::Blink))
        {
          combination.Blink = css::keywords::Blink {};
        }
        return {krys::move(combination)};
      },
      [](auto keyword) -> TextDecorationLine { return {keyword}; });
    return css::TypedValue<TextDecorationLine>::Create(krys::move(specified));
  }

  void Serialiser<EnumSet<css::computed::TextDecorationLine::Flag>>::operator()(
    StringBuilder &builder, const css::SerialisationContext &, const RenderStyle &,
    const EnumSet<css::computed::TextDecorationLine::Flag> &value) noexcept
  {
    krys_debug_assert(!value.empty());

    bool needsSpace = false;
    auto appendOption = [&](css::computed::TextDecorationLine::Flag option, css::ValueId valueID)
    {
      if (value.contains(option))
      {
        if (needsSpace)
        {
          builder.Append(u8' ');
        }
        builder.Append(css::ToLower(valueID));
        needsSpace = true;
      }
    };
    appendOption(css::computed::TextDecorationLine::Flag::Underline, css::ValueId::Underline);
    appendOption(css::computed::TextDecorationLine::Flag::Overline, css::ValueId::Overline);
    appendOption(css::computed::TextDecorationLine::Flag::LineThrough, css::ValueId::LineThrough);
    // Blink value is ignored for rendering but not for the computed value.
    appendOption(css::computed::TextDecorationLine::Flag::Blink, css::ValueId::Blink);
  }
}
