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

#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Core/Memory/PointerComparison.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Color/Specified/Color.hpp"
#include "Krystal.Web/CSS/Syntax/InputStream.hpp"
#include "Krystal.Web/CSS/Syntax/Tokenizer.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Specified/Url.hpp"
#include "Krystal.Web/CSS/Variables/VariableReference.hpp"

namespace krys::web::css::computed
{
  bool CustomProperty::operator==(const CustomProperty &other) const noexcept
  {
    if (_name != other._name || _value.index() != other._value.index())
    {
      return false;
    }

    return krys::SwitchOn(
      _value, [&](const GuaranteedInvalid &) { return true; }, [&](const Ref<VariableData> &value)
      { return ArePointingToEqualData(value, std::get<Ref<VariableData>>(other._value)); },
      [&](const CustomPropertyValue &value) { return value == std::get<CustomPropertyValue>(other._value); },
      [&](const CustomPropertyValueList &value)
      { return value == std::get<CustomPropertyValueList>(other._value); });
  }

  CSSOMString CustomProperty::PropertyValueSerialisation(const ComputedStyle &style) const noexcept
  {
    StringBuilder builder;
    PropertyValueSerialisation(builder, style);
    return krys::move(builder).ToString();
  }

  void CustomProperty::PropertyValueSerialisation(StringBuilder &builder,
                                                  const ComputedStyle &style) const noexcept
  {
    auto serialiseValue = [&](const CustomPropertyValue &value)
    {
      value.SwitchOn([&](const auto &alternative) { Serialise(builder, alternative, style); });
    };

    krys::SwitchOn(
      _value,
      [&](const GuaranteedInvalid &)
      {
        // "The guaranteed-invalid value serializes as the empty string".
        // @see https://drafts.csswg.org/css-variables-2/#guaranteed-invalid
      },
      [&](const Ref<VariableData> &value) { builder.Append(value->Serialise()); },
      [&](const CustomPropertyValue &value) { serialiseValue(value); },
      [&](const CustomPropertyValueList &valueList)
      {
        auto separator = css::ToCssText(valueList.Separator);
        for (size_t i = 0; i < valueList.Values.size(); ++i)
        {
          if (i)
          {
            builder.Append(separator);
          }
          serialiseValue(valueList.Values[i]);
        }
      });
  }

  CSSOMString
    CustomProperty::PropertyValueSerialisationForTokenization(const ComputedStyle &style) const noexcept
  {
    StringBuilder builder;
    PropertyValueSerialisationForTokenization(builder, style);
    return krys::move(builder).ToString();
  }

  void CustomProperty::PropertyValueSerialisationForTokenization(StringBuilder &builder,
                                                                 const ComputedStyle &style) const noexcept
  {
    // `PropertyValueSerialisationForTokenization` differs from `PropertyValueSerialisation` only in how it
    // handles custom `color` values:
    //
    //   `PropertyValueSerialisation`: serializes the used/resolved value of `color` values (needed for
    //   getComputedStyle)
    //   `PropertyValueSerialisationForTokenization`: serializes the computed value of `color` values (needed
    //   for style building)

    auto serialiseValue = [&](const CustomPropertyValue &value)
    {
      value.SwitchOn([&](const computed::Color &color)
                     { computed::SerialisationForCSSTokenization(builder, color); },
                     [&](const auto &alternative) { Serialise(builder, alternative, style); });
    };

    krys::SwitchOn(
      _value,
      [&](const GuaranteedInvalid &)
      {
        // "The guaranteed-invalid value serializes as the empty string".
        // @see https://drafts.csswg.org/css-variables-2/#guaranteed-invalid
      },
      [&](const Ref<VariableData> &value) { builder.Append(value->Serialise()); },
      [&](const CustomPropertyValue &value) { serialiseValue(value); },
      [&](const CustomPropertyValueList &valueList)
      {
        auto separator = css::ToCssText(valueList.Separator);
        for (size_t i = 0; i < valueList.Values.size(); ++i)
        {
          if (i)
          {
            builder.Append(separator);
          }
          serialiseValue(valueList.Values[i]);
        }
      });
  }

  const List<Token> &CustomProperty::Tokens() const noexcept
  {
    return krys::SwitchOn(
      _value, [&](const Ref<VariableData> &value) -> const List<Token> & { return value->Tokens(); },
      [&](const auto &) -> const List<Token> &
      {
        if (!_cachedTokens)
        {
          InputStream input {
            PropertyValueSerialisationForTokenization(ComputedStyle::DefaultStyleSingleton())};
          Tokenizer tokenizer {input};
          std::ignore = tokenizer.PumpTokenizer();
          _cachedTokens = VariableData::Create(tokenizer.Tokens());
        }
        return _cachedTokens->Tokens();
      });
  }
}
