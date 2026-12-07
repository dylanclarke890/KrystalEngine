/*
 * Copyright (C) 2016-2021 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  CustomProperty CustomProperty::CreateEmpty(const CSSOMStringAtom &name) noexcept
  {
    static NeverDestroyed<Ref<VariableData>> empty {VariableData::Create(TokenRange(Span<const Token> {}))};
    return {.Name = name, .Value = Ref<VariableData> {*empty}};
  }

  Maybe<GlobalKeyword> CustomProperty::TryGlobalKeyword() const noexcept
  {
    const auto *keyword = std::get_if<GlobalKeyword>(&Value);
    return keyword ? Maybe<GlobalKeyword> {*keyword} : null;
  }

  bool CustomProperty::operator==(const CustomProperty &other) const noexcept
  {
    if (Name != other.Name || Value.index() != other.Value.index())
    {
      return false;
    }

    return krys::SwitchOn(
      Value, [&](const Ref<VariableReference> &value)
      { return *value == *std::get<Ref<VariableReference>>(other.Value); },
      [&](const Ref<VariableData> &value)
      {
        const auto &otherValue = std::get<Ref<VariableData>>(other.Value);
        return value.get() == otherValue.get() || *value == *otherValue;
      },
      [&](GlobalKeyword keyword) { return keyword == std::get<GlobalKeyword>(other.Value); });
  }

  bool CustomProperty::IsCurrentColor() const noexcept
  {
    // FIXME: Registered properties?
    auto tokenRange = krys::SwitchOn(
      Value, [](const Ref<VariableReference> &reference) { return reference->Data().TokenRange(); },
      [](const Ref<VariableData> &data) { return data->TokenRange(); },
      [](GlobalKeyword) { return TokenRange(Span<const Token> {}); });

    if (tokenRange.IsAtEnd())
    {
      return false;
    }

    const Token &token = tokenRange.ConsumeIncludingWhitespace();
    if (!tokenRange.IsAtEnd())
    {
      return false;
    }

    // FIXME: This should probably check all tokens.
    return token.ValueId() == ValueId::Currentcolor;
  }
}

namespace krys::web::css
{
  void Serialiser<specified::CustomProperty>::operator()(StringBuilder &builder,
                                                         const SerialisationContext &context,
                                                         const specified::CustomProperty &value) noexcept
  {
    krys::SwitchOn(
      value.Value,
      [&](const Ref<VariableReference> &reference) { builder.Append(reference->CssText(context)); },
      [&](const Ref<VariableData> &data) { builder.Append(data->Serialise()); },
      [&](GlobalKeyword keyword) { builder.Append(ToLower(ToValueId(keyword))); });
  }

  template struct SpecifiedType<specified::CustomProperty>;
}
