/*
 * Copyright (C) 2007, 2008, 2012, 2014 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/Animations/CSSKeyframeRule.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Css/Modules/Animations/CSSKeyframesRule.hpp"
#include "Krystal.Web/Css/Modules/Animations/KeyframeRule.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleProperties.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/MutableStyleProperties.hpp"

namespace krys::web
{
  CSSKeyframeRule::CSSKeyframeRule(css::KeyframeRule &keyframe, CSSKeyframesRule *parent) noexcept
      : CSSRule(nullptr), _keyframe(ShareRef(keyframe))
  {
    SetParentRule(parent);
  }

  CSSKeyframeRule::~CSSKeyframeRule() noexcept
  {
    if (_propertiesCSSOMWrapper)
    {
      _propertiesCSSOMWrapper->ClearParentRule();
    }
  }

  CSSOMString CSSKeyframeRule::CssText() const noexcept
  {
    return _keyframe->CssText();
  }

  CSSOMString CSSKeyframeRule::KeyText() const noexcept
  {
    return _keyframe->KeyText();
  }

  ExceptionOr<void> CSSKeyframeRule::SetKeyText(const CSSOMString &text) noexcept
  {
    CSSStyleSheet::RuleMutationScope mutationScope(this);
    if (!_keyframe->SetKeyText(text))
    {
      return ExceptionCode::SyntaxError;
    }
    return {};
  }

  CSSStyleProperties &CSSKeyframeRule::Style() noexcept
  {
    if (!_propertiesCSSOMWrapper)
    {
      _propertiesCSSOMWrapper = StyleRuleCSSStyleProperties::Create(_keyframe->MutableProperties(), *this);
    }
    return *_propertiesCSSOMWrapper;
  }

  void CSSKeyframeRule::Reattach(css::Rule &) noexcept
  {
    // No need to reattach, the underlying data is shareable on mutation.
    krys_debug_assert(false);
  }
}
