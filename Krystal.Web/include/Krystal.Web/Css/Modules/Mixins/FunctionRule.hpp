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

#include "Krystal.Web/Css/Modules/PropertiesValuesApi/CustomPropertySyntax.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableData.hpp"
#include "Krystal.Web/Css/Rules/Rule.hpp"

namespace krys::web::css
{
  /// @brief `@function`: a custom function's name, parameters, return type and body.
  class FunctionRule final : public GroupRule
  {
  public:
    struct Parameter
    {
      CSSOMStringAtom Name;
      CustomPropertySyntax Type;
      RefPtr<VariableData> DefaultValue;
    };

  private:
    const CSSOMStringAtom _name;
    const List<Parameter> _parameters;
    const CustomPropertySyntax _returnType;

    FunctionRule(CSSOMStringAtom name, List<Parameter> &&parameters, CustomPropertySyntax &&returnType,
                 List<Ref<Rule>> &&rules) noexcept;

    FunctionRule(const FunctionRule &other) noexcept;

  public:
    KRYS_NODISCARD static Ref<FunctionRule> Create(const CSSOMStringAtom &name, List<Parameter> &&parameters,
                                                   CustomPropertySyntax &&returnType,
                                                   List<Ref<Rule>> &&rules) noexcept;

    KRYS_NODISCARD Ref<FunctionRule> Copy() const noexcept;

    KRYS_NODISCARD const CSSOMStringAtom &Name() const noexcept
    {
      return _name;
    }

    KRYS_NODISCARD const List<Parameter> &Parameters() const noexcept
    {
      return _parameters;
    }

    KRYS_NODISCARD const CustomPropertySyntax &ReturnType() const noexcept
    {
      return _returnType;
    }
  };

  /// @brief The declarations in the body of `@function`.
  class FunctionDeclarationsRule final : public Rule
  {
  private:
    Ref<StyleProperties> _properties;

    explicit FunctionDeclarationsRule(Ref<StyleProperties> &&properties) noexcept;

    FunctionDeclarationsRule(const FunctionDeclarationsRule &other) noexcept;

  public:
    ~FunctionDeclarationsRule() noexcept;

    KRYS_NODISCARD static Ref<FunctionDeclarationsRule> Create(Ref<StyleProperties> &&properties) noexcept;

    KRYS_NODISCARD Ref<FunctionDeclarationsRule> Copy() const noexcept;

    /// @note Only contains the `result` descriptor and custom properties.
    KRYS_NODISCARD const StyleProperties &Properties() const noexcept
    {
      return *_properties;
    }

    KRYS_NODISCARD MutableStyleProperties &MutableProperties() noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::css::FunctionRule)
  KRYS_NODISCARD static bool IsType(const krys::web::css::Rule &rule) noexcept
  {
    return rule.Type() == krys::web::css::RuleType::Function;
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::css::FunctionDeclarationsRule)
  KRYS_NODISCARD static bool IsType(const krys::web::css::Rule &rule) noexcept
  {
    return rule.Type() == krys::web::css::RuleType::FunctionDeclarations;
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
