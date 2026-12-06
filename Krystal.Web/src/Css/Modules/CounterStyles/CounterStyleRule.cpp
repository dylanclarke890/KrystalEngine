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

#include "Krystal.Web/Css/Modules/CounterStyles/CounterStyleRule.hpp"
#include "Krystal.Core/Move.hpp"

namespace krys::web::css
{
  CounterStyleRule::CounterStyleRule(CSSOMStringAtom name, CounterStyleDescriptors &&descriptors) noexcept
      : Rule(RuleType::CounterStyle), _name(krys::move(name)), _descriptors(krys::move(descriptors))
  {
  }

  CounterStyleRule::~CounterStyleRule() noexcept = default;

  Ref<CounterStyleRule> CounterStyleRule::Create(const CSSOMStringAtom &name,
                                                 CounterStyleDescriptors &&descriptors) noexcept
  {
    return AdoptRef(*new CounterStyleRule(name, krys::move(descriptors)));
  }

  Ref<CounterStyleRule> CounterStyleRule::Copy() const noexcept
  {
    return AdoptRef(*new CounterStyleRule(*this));
  }
}
