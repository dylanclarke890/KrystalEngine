/*
 * Copyright (C) 2024-2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *        notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *        notice, this list of conditions and the following disclaimer in the
 *        documentation and/or other materials provided with the distribution.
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

#include "Krystal.Web/Css/Modules/AnchorPosition/CSSPositionTryRule.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Internals/Rules/PositionTryRule.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/CSSPositionTryDescriptors.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"

namespace krys::web
{
  CSSPositionTryRule::CSSPositionTryRule(css::PositionTryRule &rule, CSSStyleSheet *parent) noexcept
      : CSSRule(parent), _positionTryRule(ShareRef(rule))
  {
  }

  CSSPositionTryRule::~CSSPositionTryRule() noexcept = default;

  Ref<CSSPositionTryRule> CSSPositionTryRule::Create(css::PositionTryRule &rule,
                                                     CSSStyleSheet *parent) noexcept
  {
    return AdoptRef(*new CSSPositionTryRule(rule, parent));
  }

  CSSOMString CSSPositionTryRule::CssText() const noexcept
  {
    StringBuilder builder;
    builder.Append(u8"@position-try ", Name().View(), u8" {");

    if (auto declarations = _positionTryRule->Properties().AsText(css::DefaultSerialisationContext());
        !declarations.empty())
    {
      builder.Append(u8" ", declarations, u8' ');
    }
    else
    {
      builder.Append(u8' ');
    }

    builder.Append(u8'}');
    return krys::move(builder).ToString();
  }

  void CSSPositionTryRule::Reattach(css::Rule &rule) noexcept
  {
    _positionTryRule = ShareRef(Downcast<css::PositionTryRule>(rule));
    if (auto propertiesCSSOMWrapper = _propertiesCSSOMWrapper)
    {
      propertiesCSSOMWrapper->Reattach(_positionTryRule->MutableProperties());
    }
  }

  const CSSOMStringAtom &CSSPositionTryRule::Name() const noexcept
  {
    return _positionTryRule->Name();
  }

  CSSPositionTryDescriptors &CSSPositionTryRule::Style() noexcept
  {
    auto &mutableProperties = _positionTryRule->MutableProperties();
    if (!_propertiesCSSOMWrapper)
    {
      _propertiesCSSOMWrapper = CSSPositionTryDescriptors::Create(mutableProperties, *this);
    }
    return *_propertiesCSSOMWrapper;
  }
}
