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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/RuleCSSDescriptors.hpp"

namespace krys::web::css
{
  class FunctionDeclarationsRule;
}

namespace krys::web
{
  class CSSFunctionDeclarations;

  /// @brief The descriptors of the declarations in an `@function` rule, exposed to scripts.
  /// @see https://drafts.csswg.org/css-mixins/#cssfunctiondescriptors
  class CSSFunctionDescriptors final : public RuleCSSDescriptors
  {
  private:
    Ref<css::FunctionDeclarationsRule> _rule;

    CSSFunctionDescriptors(css::FunctionDeclarationsRule &rule, CSSFunctionDeclarations &parentRule) noexcept;

  public:
    ~CSSFunctionDescriptors() noexcept override;

    KRYS_NODISCARD static Ref<CSSFunctionDescriptors> Create(css::FunctionDeclarationsRule &rule,
                                                             CSSFunctionDeclarations &parentRule) noexcept;

    KRYS_NODISCARD StyleDeclarationType GetStyleDeclarationType() const noexcept final
    {
      return StyleDeclarationType::Function;
    }

    KRYS_NODISCARD CSSOMString Result() const noexcept;

    ExceptionOr<void> SetResult(const CSSOMString &value) noexcept;

    void Reattach(css::FunctionDeclarationsRule &rule) noexcept;

  private:
    KRYS_NODISCARD uint32 Length() const noexcept final;

    KRYS_NODISCARD CSSOMString Item(uint32 index) const noexcept final;

    KRYS_NODISCARD CSSOMString GetPropertyValue(const CSSOMString &propertyName) noexcept final;

    KRYS_NODISCARD CSSOMString GetPropertyPriority(const CSSOMString &propertyName) noexcept final;

    ExceptionOr<void> SetProperty(const CSSOMString &propertyName, const CSSOMString &value,
                                  const CSSOMString &priority) noexcept final;

    ExceptionOr<CSSOMString> RemoveProperty(const CSSOMString &propertyName) noexcept final;

    KRYS_NODISCARD CSSOMString CssText() const noexcept final;

    ExceptionOr<void> SetCssText(const CSSOMString &text) noexcept final;

    KRYS_NODISCARD css::RuleType GetRuleType() const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::CSSFunctionDescriptors)
  KRYS_NODISCARD static bool IsType(const krys::web::CSSStyleDeclaration &declaration) noexcept
  {
    return declaration.GetStyleDeclarationType() == krys::web::StyleDeclarationType::Function;
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
