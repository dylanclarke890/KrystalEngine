/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/CSSOM/RuleCSSDescriptors.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSRule.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"

namespace krys::web
{
  RuleCSSDescriptors::RuleCSSDescriptors(CSSRule &parentRule) noexcept
      : _parentRule(CreateWeakPtr(&parentRule))
  {
  }

  RuleCSSDescriptors::~RuleCSSDescriptors() noexcept = default;

  bool RuleCSSDescriptors::WillMutate() noexcept
  {
    auto *parentRule = _parentRule.get();
    krys_debug_assert(parentRule);
    if (!parentRule)
    {
      return false;
    }

    auto *parentStyleSheet = parentRule->ParentStyleSheet();
    krys_debug_assert(parentStyleSheet);
    if (!parentStyleSheet)
    {
      return false;
    }

    std::ignore = parentStyleSheet->WillMutateRules();
    return true;
  }

  void RuleCSSDescriptors::DidMutate() noexcept
  {
    auto *parentRule = _parentRule.get();
    krys_debug_assert(parentRule);
    if (!parentRule)
    {
      return;
    }

    auto *parentStyleSheet = parentRule->ParentStyleSheet();
    krys_debug_assert(parentStyleSheet);
    if (!parentStyleSheet)
    {
      return;
    }

    // Style sheet mutation needs to be signaled even if the change failed. WillMutate*/DidMutate* must pair.
    parentStyleSheet->DidMutateRuleFromCSSStyleDeclaration();
  }

  CSSStyleSheet *RuleCSSDescriptors::ParentStyleSheet() const noexcept
  {
    auto *parentRule = _parentRule.get();
    if (!parentRule)
    {
      return nullptr;
    }
    return parentRule->ParentStyleSheet();
  }

  CSSRule *RuleCSSDescriptors::ParentRule() const noexcept
  {
    return _parentRule.get();
  }

  css::ParserContext RuleCSSDescriptors::CssParserContext() const noexcept
  {
    auto *cssStyleSheet = ParentStyleSheet();
    auto context = cssStyleSheet ? cssStyleSheet->Contents().GetParserContext() : css::StrictParserContext();
    context.EnclosingRuleType = GetRuleType();
    return context;
  }
}
