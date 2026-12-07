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

#include "Krystal.Web/Css/Internals/Rules/FunctionRule.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/Css/Properties/DescriptorId.hpp"

namespace krys::web::css
{
  using namespace std::string_view_literals;

  Ref<FunctionRule> FunctionRule::Create(const CSSOMStringAtom &name, List<Parameter> &&parameters,
                                         CustomPropertySyntax &&returnType, List<Ref<Rule>> &&rules) noexcept
  {
    return AdoptRef(
      *new FunctionRule(name, krys::move(parameters), krys::move(returnType), krys::move(rules)));
  }

  FunctionRule::FunctionRule(CSSOMStringAtom name, List<Parameter> &&parameters,
                             CustomPropertySyntax &&returnType, List<Ref<Rule>> &&rules) noexcept
      : GroupRule(RuleType::Function, krys::move(rules)), _name(krys::move(name)),
        _parameters(krys::move(parameters)), _returnType(krys::move(returnType))
  {
  }

  FunctionRule::FunctionRule(const FunctionRule &other) noexcept = default;

  Ref<FunctionRule> FunctionRule::Copy() const noexcept
  {
    return AdoptRef(*new FunctionRule(*this));
  }

  FunctionDeclarationsRule::FunctionDeclarationsRule(Ref<const StyleProperties> customProperties,
                                                     RefPtr<const VariableData> result,
                                                     size_t resultPosition) noexcept
      : Rule(RuleType::FunctionDeclarations), _customProperties(krys::move(customProperties)),
        _result(krys::move(result)), _resultPosition(resultPosition)
  {
  }

  FunctionDeclarationsRule::FunctionDeclarationsRule(const FunctionDeclarationsRule &other) noexcept =
    default;

  FunctionDeclarationsRule::~FunctionDeclarationsRule() noexcept = default;

  Ref<FunctionDeclarationsRule> FunctionDeclarationsRule::Create(Ref<const StyleProperties> customProperties,
                                                                 RefPtr<const VariableData> result,
                                                                 size_t resultPosition) noexcept
  {
    return AdoptRef(
      *new FunctionDeclarationsRule(krys::move(customProperties), krys::move(result), resultPosition));
  }

  Ref<FunctionDeclarationsRule> FunctionDeclarationsRule::Copy() const noexcept
  {
    return AdoptRef(*new FunctionDeclarationsRule(*this));
  }

  uint32 FunctionDeclarationsRule::DeclarationCount() const noexcept
  {
    return static_cast<uint32>(_customProperties->size()) + (_result ? 1u : 0u);
  }

  CSSOMString FunctionDeclarationsRule::DeclarationNameAt(uint32 index) const noexcept
  {
    krys_debug_assert(index < DeclarationCount());
    if (_result && index == _resultPosition)
    {
      return CSSOMString(ToString(DescriptorId::FunctionResult));
    }
    return _customProperties->PropertyAt(_result && index > _resultPosition ? index - 1u : index).CssName();
  }

  CSSOMString FunctionDeclarationsRule::DeclarationsText(const SerialisationContext &context) const noexcept
  {
    StringBuilder builder;
    for (auto i = 0u; i < DeclarationCount(); ++i)
    {
      builder.Append(i ? u8" "sv : u8""sv, DeclarationNameAt(i), u8": ");
      if (_result && i == _resultPosition)
      {
        builder.Append(_result->Serialise());
      }
      else
      {
        const auto &property = _customProperties->PropertyAt(_result && i > _resultPosition ? i - 1u : i);
        builder.Append(property.CssText(context));
      }
      builder.Append(u8';');
    }
    return krys::move(builder).ToString();
  }
}
