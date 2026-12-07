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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/Css/Internals/Rules/RuleType.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleDeclaration.hpp"

namespace krys::web::css
{
  struct ParserContext;
}

namespace krys::web
{
  /// @brief The base of the descriptor blocks exposed to scripts: those of `@font-face`, `@position-try` and
  /// `@function`.
  class RuleCSSDescriptors : public CSSStyleDeclaration, public RefCounted<RuleCSSDescriptors>
  {
  private:
    WeakPtr<CSSRule> _parentRule;

  protected:
    explicit RuleCSSDescriptors(CSSRule &parentRule) noexcept;

  public:
    ~RuleCSSDescriptors() noexcept override;

    void AddRef() const noexcept final
    {
      RefCounted::AddRef();
    }

    void SubRef() const noexcept final
    {
      RefCounted::SubRef();
    }

    KRYS_NODISCARD uint32 GetRefCount() const noexcept final
    {
      return RefCounted::GetRefCount();
    }

    void ClearParentRule() noexcept
    {
      _parentRule = nullptr;
    }

    KRYS_NODISCARD virtual css::RuleType GetRuleType() const noexcept = 0;

  protected:
    KRYS_NODISCARD CSSStyleSheet *ParentStyleSheet() const noexcept final;

    KRYS_NODISCARD CSSRule *ParentRule() const noexcept final;

    /// @brief Readies the style sheet for a change, which `DidMutate` must follow.
    /// @return Whether the descriptors can change: not once their rule has left its style sheet.
    KRYS_NODISCARD bool WillMutate() noexcept;

    void DidMutate() noexcept;

    KRYS_NODISCARD css::ParserContext CssParserContext() const noexcept;
  };
}
