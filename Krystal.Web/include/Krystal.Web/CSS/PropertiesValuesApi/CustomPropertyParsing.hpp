// Copyright 2015 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2022 Apple Inc. All rights reserved.
// Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//    * Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
//    * Neither the name of Google Inc. nor the names of its
// contributors may be used to endorse or promote products derived from
// this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"

namespace krys::web::css::computed
{
  class CustomProperty;
}

namespace krys::web::css
{
  class ComputationContext;
}

namespace krys::web::css
{
  class TokenRange;

  struct ComputedStyleDependencies;
  struct CustomPropertySyntax;
  struct ParserContext;

  enum class GlobalKeyword : uint8;

  /// @brief Parses @p tokens as a value of registered custom property @p name, at computed-value time.
  /// @return The computed value or a CSS-wide keyword, or null if @p tokens match neither.
  /// @see https://drafts.css-houdini.org/css-properties-values-api-1/#calculation-of-computed-values
  KRYS_NODISCARD Maybe<Variant<Ref<const computed::CustomProperty>, GlobalKeyword>>
    ParseCustomPropertyValue(const CSSOMStringAtom &name, const CustomPropertySyntax &syntax,
                             TokenRange tokens, ComputationContext &computationContext,
                             const ParserContext &context) noexcept;

  /// @brief Parses @p tokens as the `initial-value` of registered custom property @p name.
  /// @return The computed initial value, or null if @p tokens don't match the syntax or are a CSS-wide
  /// keyword.
  /// @see https://drafts.css-houdini.org/css-properties-values-api-1/#initial-value-descriptor
  KRYS_NODISCARD RefPtr<const computed::CustomProperty>
    ParseCustomPropertyInitialValue(const CSSOMStringAtom &name, const CustomPropertySyntax &syntax,
                                    TokenRange tokens, ComputationContext &computationContext,
                                    const ParserContext &context) noexcept;

  /// @brief What computing @p tokens, parsed with @p syntax, depends on, such as `em` on the font size;
  /// nothing if they don't match it.
  KRYS_NODISCARD ComputedStyleDependencies CollectCustomPropertyValueDependencies(
    const CustomPropertySyntax &syntax, TokenRange tokens, const ParserContext &context) noexcept;

  /// @brief Whether @p tokens match @p syntax.
  KRYS_NODISCARD bool IsValidCustomPropertyValue(const CustomPropertySyntax &syntax, TokenRange tokens,
                                                 const ParserContext &context) noexcept;
}
