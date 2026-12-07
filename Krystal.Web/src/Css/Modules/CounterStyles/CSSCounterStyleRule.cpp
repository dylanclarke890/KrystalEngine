/*
 * Copyright (C) 2021 Tyler Wilcock <twilco.o@protonmail.com>.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/CounterStyles/CSSCounterStyleRule.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/CounterStyleDescriptors.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/CounterStyleRule.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/Css/Modules/Syntax/DescriptorParsing.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Properties/Descriptors.hpp"

namespace krys::web
{
  CSSCounterStyleRule::CSSCounterStyleRule(css::CounterStyleRule &counterStyleRule,
                                           CSSStyleSheet *parent) noexcept
      : CSSRule(parent), _counterStyleRule(ShareRef(counterStyleRule))
  {
  }

  CSSCounterStyleRule::~CSSCounterStyleRule() noexcept = default;

  Ref<CSSCounterStyleRule> CSSCounterStyleRule::Create(css::CounterStyleRule &rule,
                                                       CSSStyleSheet *sheet) noexcept
  {
    return AdoptRef(*new CSSCounterStyleRule(rule, sheet));
  }

  const css::CounterStyleDescriptors &CSSCounterStyleRule::Descriptors() const noexcept
  {
    return _counterStyleRule->Descriptors();
  }

  css::CounterStyleDescriptors &CSSCounterStyleRule::MutableDescriptors() noexcept
  {
    return _counterStyleRule->MutableDescriptors();
  }

  CSSOMString CSSCounterStyleRule::Name() const noexcept
  {
    return _counterStyleRule->Name().ToString();
  }

  CSSOMString CSSCounterStyleRule::System() const noexcept
  {
    return _counterStyleRule->System();
  }

  CSSOMString CSSCounterStyleRule::Negative() const noexcept
  {
    return _counterStyleRule->Negative();
  }

  CSSOMString CSSCounterStyleRule::Prefix() const noexcept
  {
    return _counterStyleRule->Prefix();
  }

  CSSOMString CSSCounterStyleRule::Suffix() const noexcept
  {
    return _counterStyleRule->Suffix();
  }

  CSSOMString CSSCounterStyleRule::Range() const noexcept
  {
    return _counterStyleRule->Range();
  }

  CSSOMString CSSCounterStyleRule::Pad() const noexcept
  {
    return _counterStyleRule->Pad();
  }

  CSSOMString CSSCounterStyleRule::Fallback() const noexcept
  {
    return _counterStyleRule->Fallback();
  }

  CSSOMString CSSCounterStyleRule::Symbols() const noexcept
  {
    return _counterStyleRule->Symbols();
  }

  CSSOMString CSSCounterStyleRule::AdditiveSymbols() const noexcept
  {
    return _counterStyleRule->AdditiveSymbols();
  }

  CSSOMString CSSCounterStyleRule::SpeakAs() const noexcept
  {
    return _counterStyleRule->SpeakAs();
  }

  CSSOMString CSSCounterStyleRule::CssText() const noexcept
  {
    CSSOMString result;
    result.append(u8"@counter-style ").append(Name()).append(u8" {");

    auto appendDescriptor = [&](CSSOMStringView name, const CSSOMString &text)
    {
      if (!text.empty())
      {
        result.append(u8" ").append(name).append(u8": ").append(text).push_back(u8';');
      }
    };

    appendDescriptor(u8"system", System());
    appendDescriptor(u8"symbols", Symbols());
    appendDescriptor(u8"additive-symbols", AdditiveSymbols());
    appendDescriptor(u8"negative", Negative());
    appendDescriptor(u8"prefix", Prefix());
    appendDescriptor(u8"suffix", Suffix());
    appendDescriptor(u8"pad", Pad());
    appendDescriptor(u8"range", Range());
    appendDescriptor(u8"fallback", Fallback());
    appendDescriptor(u8"speak-as", SpeakAs());

    result.append(u8" }");
    return result;
  }

  void CSSCounterStyleRule::Reattach(css::Rule &rule) noexcept
  {
    _counterStyleRule = ShareRef(Downcast<css::CounterStyleRule>(rule));
  }

  css::specified::CounterStyleDescriptors
    CSSCounterStyleRule::ParseDescriptor(css::DescriptorId id, const CSSOMString &text) const noexcept
  {
    css::specified::CounterStyleDescriptors descriptors;
    std::ignore = css::ParseDescriptor(descriptors, id, text, GetParserContext());
    return descriptors;
  }

  // https://drafts.csswg.org/css-counter-styles-3/#dom-csscounterstylerule-name
  void CSSCounterStyleRule::SetName(const CSSOMString &text) noexcept
  {
    css::InputStream inputStream {text};
    css::Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto tokenRange = tokenizer.Tokens();
    auto name = css::parse_property::ConsumeCounterStyleNameInPrelude(tokenRange);
    if (name == null)
    {
      return;
    }

    CSSStyleSheet::RuleMutationScope mutationScope(this);
    _counterStyleRule->SetName(name);
    MutableDescriptors().SetName(krys::move(name));
  }

  void CSSCounterStyleRule::SetSystem(const CSSOMString &text) noexcept
  {
    auto system = ParseDescriptor(css::DescriptorId::CounterStyleSystem, text).System;
    if (!system)
    {
      return;
    }

    // If the attribute being set is `system`, and the new value would change the algorithm used, do nothing
    // and abort these steps.
    // (It's okay to change an aspect of the algorithm, like the first symbol value of a `fixed` system.)
    // https://www.w3.org/TR/css-counter-styles-3/#the-csscounterstylerule-interface
    if (css::ToCounterStyleSystem(*system) != Descriptors().System)
    {
      return;
    }

    CSSStyleSheet::RuleMutationScope mutationScope(this);
    MutableDescriptors().SetSystemData(css::ToCounterStyleSystemData(*system));
  }

  void CSSCounterStyleRule::SetNegative(const CSSOMString &text) noexcept
  {
    auto newValue = ParseDescriptor(css::DescriptorId::CounterStyleNegative, text).Negative;
    if (!newValue)
    {
      return;
    }

    CSSStyleSheet::RuleMutationScope mutationScope(this);
    MutableDescriptors().SetNegative(css::ToCounterStyleNegativeSymbols(*newValue));
  }

  void CSSCounterStyleRule::SetPrefix(const CSSOMString &text) noexcept
  {
    auto newValue = ParseDescriptor(css::DescriptorId::CounterStylePrefix, text).Prefix;
    if (!newValue)
    {
      return;
    }

    CSSStyleSheet::RuleMutationScope mutationScope(this);
    MutableDescriptors().SetPrefix(css::ToCounterStyleSymbol(*newValue));
  }

  void CSSCounterStyleRule::SetSuffix(const CSSOMString &text) noexcept
  {
    auto newValue = ParseDescriptor(css::DescriptorId::CounterStyleSuffix, text).Suffix;
    if (!newValue)
    {
      return;
    }

    CSSStyleSheet::RuleMutationScope mutationScope(this);
    MutableDescriptors().SetSuffix(css::ToCounterStyleSymbol(*newValue));
  }

  void CSSCounterStyleRule::SetRange(const CSSOMString &text) noexcept
  {
    auto newValue = ParseDescriptor(css::DescriptorId::CounterStyleRange, text).Range;
    if (!newValue)
    {
      return;
    }

    CSSStyleSheet::RuleMutationScope mutationScope(this);
    MutableDescriptors().SetRanges(css::ToCounterStyleRanges(*newValue));
  }

  void CSSCounterStyleRule::SetPad(const CSSOMString &text) noexcept
  {
    auto newValue = ParseDescriptor(css::DescriptorId::CounterStylePad, text).Pad;
    if (!newValue)
    {
      return;
    }

    CSSStyleSheet::RuleMutationScope mutationScope(this);
    MutableDescriptors().SetPad(css::ToCounterStylePad(*newValue));
  }

  void CSSCounterStyleRule::SetFallback(const CSSOMString &text) noexcept
  {
    auto newValue = ParseDescriptor(css::DescriptorId::CounterStyleFallback, text).Fallback;
    if (!newValue)
    {
      return;
    }

    CSSStyleSheet::RuleMutationScope mutationScope(this);
    MutableDescriptors().SetFallbackName(CSSOMStringAtom(newValue->Value));
  }

  void CSSCounterStyleRule::SetSymbols(const CSSOMString &text) noexcept
  {
    auto newValue = ParseDescriptor(css::DescriptorId::CounterStyleSymbols, text).Symbols;
    if (!newValue)
    {
      return;
    }

    CSSStyleSheet::RuleMutationScope mutationScope(this);
    MutableDescriptors().SetSymbols(css::ToCounterStyleSymbols(*newValue));
  }

  void CSSCounterStyleRule::SetAdditiveSymbols(const CSSOMString &text) noexcept
  {
    auto newValue = ParseDescriptor(css::DescriptorId::CounterStyleAdditiveSymbols, text).AdditiveSymbols;
    if (!newValue)
    {
      return;
    }

    CSSStyleSheet::RuleMutationScope mutationScope(this);
    MutableDescriptors().SetAdditiveSymbols(css::ToCounterStyleAdditiveSymbols(*newValue));
  }

  void CSSCounterStyleRule::SetSpeakAs(const CSSOMString &) noexcept
  {
    // FIXME: @counter-style speak-as not supported (rdar://103019111).
  }
}
