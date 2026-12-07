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

#include "Krystal.Web/Css/Modules/Mixins/CSSFunctionDescriptors.hpp"
#include "Krystal.Web/Css/Internals/KeywordLookup.hpp"
#include "Krystal.Web/Css/Internals/Rules/FunctionRule.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/Css/Modules/Mixins/CSSFunctionDeclarations.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"
#include "Krystal.Web/Css/Properties/Descriptors.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"

namespace krys::web
{
  CSSFunctionDescriptors::CSSFunctionDescriptors(css::FunctionDeclarationsRule &rule,
                                                 CSSFunctionDeclarations &parentRule) noexcept
      : RuleCSSDescriptors(parentRule), _rule(ShareRef(rule))
  {
  }

  CSSFunctionDescriptors::~CSSFunctionDescriptors() noexcept = default;

  Ref<CSSFunctionDescriptors> CSSFunctionDescriptors::Create(css::FunctionDeclarationsRule &rule,
                                                             CSSFunctionDeclarations &parentRule) noexcept
  {
    return AdoptRef(*new CSSFunctionDescriptors(rule, parentRule));
  }

  css::RuleType CSSFunctionDescriptors::GetRuleType() const noexcept
  {
    return css::RuleType::FunctionDeclarations;
  }

  void CSSFunctionDescriptors::Reattach(css::FunctionDeclarationsRule &rule) noexcept
  {
    _rule = ShareRef(rule);
  }

#pragma region CSSStyleDeclaration

  uint32 CSSFunctionDescriptors::Length() const noexcept
  {
    return _rule->DeclarationCount();
  }

  CSSOMString CSSFunctionDescriptors::Item(uint32 index) const noexcept
  {
    return index < _rule->DeclarationCount() ? _rule->DeclarationNameAt(index) : CSSOMString();
  }

  CSSOMString CSSFunctionDescriptors::GetPropertyValue(const CSSOMString &propertyName) noexcept
  {
    if (css::IsCustomPropertyName(propertyName))
    {
      return _rule->CustomProperties().GetCustomPropertyValue(propertyName);
    }
    return css::specified::FunctionDescriptors::Find(propertyName) == css::DescriptorId::FunctionResult
             ? Result()
             : CSSOMString();
  }

  CSSOMString CSSFunctionDescriptors::GetPropertyPriority(const CSSOMString &) noexcept
  {
    // A function's declarations don't allow !important.
    return {};
  }

  CSSOMString CSSFunctionDescriptors::CssText() const noexcept
  {
    return _rule->DeclarationsText(css::DefaultSerialisationContext());
  }

  // FIXME: The setters need <declaration-rule-list> parsing.

  ExceptionOr<void> CSSFunctionDescriptors::SetProperty(const CSSOMString &, const CSSOMString &,
                                                        const CSSOMString &) noexcept
  {
    return {};
  }

  ExceptionOr<CSSOMString> CSSFunctionDescriptors::RemoveProperty(const CSSOMString &) noexcept
  {
    return CSSOMString();
  }

  ExceptionOr<void> CSSFunctionDescriptors::SetCssText(const CSSOMString &) noexcept
  {
    return {};
  }

#pragma endregion

#pragma region Descriptors

  // @function 'result'
  CSSOMString CSSFunctionDescriptors::Result() const noexcept
  {
    const auto *result = _rule->Result();
    return result ? result->Serialise() : CSSOMString();
  }

  ExceptionOr<void> CSSFunctionDescriptors::SetResult(const CSSOMString &) noexcept
  {
    return {};
  }

#pragma endregion
}
