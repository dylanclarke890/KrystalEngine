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

#include "Krystal.Web/Css/Modules/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Core/Memory/PointerComparison.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/ValueListBuilder.hpp"
#include "Krystal.Web/Css/Values/VariableReferenceValue.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style
{
  namespace
  {
    /// @brief An item of a registered custom property's list.
    using SpecifiedItem =
      Variant<css::specified::LengthPercentage<>, css::specified::Length<>, css::specified::Number<>,
              css::specified::Percentage<>, css::specified::Angle<>, css::specified::Time<>,
              css::specified::Resolution<>, css::specified::Image, css::specified::Color, css::specified::Url,
              css::CustomIdentifier, CSSOMString, css::specified::TransformFunction>;
  }

  bool CustomProperty::operator==(const CustomProperty &other) const noexcept
  {
    if (_name != other._name || _value.index() != other._value.index())
    {
      return false;
    }

    return krys::SwitchOn(
      _value, [&](const GuaranteedInvalid &) { return true; }, [&](const Ref<css::VariableData> &value)
      { return ArePointingToEqualData(value, std::get<Ref<css::VariableData>>(other._value)); },
      [&](const Value &value) { return value == std::get<Value>(other._value); },
      [&](const ValueList &value) { return value == std::get<ValueList>(other._value); });
  }

  RefPtr<css::Value> CustomProperty::PropertyValue(const RenderStyle &style) const noexcept
  {
    auto visit = [&](const Value &value, auto create)
    {
      return krys::SwitchOn(
        value,
        [&](const css::computed::ImageWrapper &image)
        {
          auto computed = image.Value->ComputedStyleValue(style);
          return create(Downcast<css::TypedValue<css::specified::Image>>(*computed).Get());
        },
        [&](const css::computed::Color &colour)
        {
          return create(
            css::specified::Color {css::specified::ResolvedColor {style.ColorResolvingCurrentColor(colour)}});
        },
        [&](const css::CustomIdentifier &identifier) { return create(identifier); },
        [&](const CSSOMString &string) { return create(string); },
        [&](const auto &alternative) { return create(ConvertToCSS(alternative, style)); });
    };
    auto toValue = [&](const Value &value) -> RefPtr<css::Value>
    {
      return visit(value, []<typename T>(T specified) -> RefPtr<css::Value>
                   { return css::TypedValue<T>::Create(krys::move(specified)); });
    };

    return krys::SwitchOn(
      _value, [&](const GuaranteedInvalid &) -> RefPtr<css::Value> { return nullptr; },
      [&](const Ref<css::VariableData> &variableData) -> RefPtr<css::Value>
      { return css::VariableReferenceValue::Create(Ref<css::VariableData> {variableData}); },
      [&](const Value &value) { return toValue(value); },
      [&](const ValueList &valueList) -> RefPtr<css::Value>
      {
        if (valueList.Values.size() == 1)
        {
          return toValue(valueList.Values[0]);
        }
        auto toList = [&]<typename TList>(TList list) -> RefPtr<css::Value>
        {
          for (const auto &value : valueList.Values)
          {
            list.Value.push_back(
              visit(value, [](auto specified) { return SpecifiedItem {krys::move(specified)}; }));
          }
          return css::TypedValue<TList>::Create(krys::move(list));
        };
        return valueList.Separator == css::ValueSeparator::Comma
                 ? toList(css::CommaSeparatedList<SpecifiedItem> {})
                 : toList(css::SpaceSeparatedList<SpecifiedItem> {});
      });
  }

  CSSOMString CustomProperty::PropertyValueSerialisation(const css::SerialisationContext &context,
                                                         const RenderStyle &style) const noexcept
  {
    StringBuilder builder;
    PropertyValueSerialisation(builder, context, style);
    return krys::move(builder).ToString();
  }

  void CustomProperty::PropertyValueSerialisation(StringBuilder &builder,
                                                  const css::SerialisationContext &context,
                                                  const RenderStyle &style) const noexcept
  {
    auto serialiseValue = [&](const Value &value)
    {
      krys::SwitchOn(value, [&](const auto &alternative)
                     { style::Serialise(builder, context, style, alternative); });
    };

    krys::SwitchOn(
      _value,
      [&](const GuaranteedInvalid &)
      {
        // "The guaranteed-invalid value serializes as the empty string".
        // https://drafts.csswg.org/css-variables-2/#guaranteed-invalid
      },
      [&](const Ref<css::VariableData> &value) { builder.Append(value->Serialise()); },
      [&](const Value &value) { serialiseValue(value); },
      [&](const ValueList &valueList)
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
    CustomProperty::PropertyValueSerialisationForTokenization(const css::SerialisationContext &context,
                                                              const RenderStyle &style) const noexcept
  {
    StringBuilder builder;
    PropertyValueSerialisationForTokenization(builder, context, style);
    return krys::move(builder).ToString();
  }

  void CustomProperty::PropertyValueSerialisationForTokenization(StringBuilder &builder,
                                                                 const css::SerialisationContext &context,
                                                                 const RenderStyle &style) const noexcept
  {
    // `PropertyValueSerialisationForTokenization` differs from `PropertyValueSerialisation` only in how it
    // handles custom `color` values:
    //
    //   `PropertyValueSerialisation`: serializes the used/resolved value of `color` values (needed for
    //   getComputedStyle)
    //   `PropertyValueSerialisationForTokenization`: serializes the computed value of `color` values (needed
    //   for style building)

    auto serialiseValue = [&](const Value &value)
    {
      krys::SwitchOn(
        value, [&](const css::computed::Color &color)
        { css::computed::SerialisationForCSSTokenization(builder, context, color); },
        [&](const auto &alternative) { style::Serialise(builder, context, style, alternative); });
    };

    krys::SwitchOn(
      _value,
      [&](const GuaranteedInvalid &)
      {
        // "The guaranteed-invalid value serializes as the empty string".
        // https://drafts.csswg.org/css-variables-2/#guaranteed-invalid
      },
      [&](const Ref<css::VariableData> &value) { builder.Append(value->Serialise()); },
      [&](const Value &value) { serialiseValue(value); },
      [&](const ValueList &valueList)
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

  const List<css::Token> &CustomProperty::Tokens() const noexcept
  {
    return krys::SwitchOn(
      _value,
      [&](const Ref<css::VariableData> &value) -> const List<css::Token> & { return value->Tokens(); },
      [&](const auto &) -> const List<css::Token> &
      {
        if (!_cachedTokens)
        {
          css::InputStream input {PropertyValueSerialisationForTokenization(
            css::DefaultSerialisationContext(), RenderStyle::DefaultStyleSingleton())};
          css::Tokenizer tokenizer {input};
          std::ignore = tokenizer.PumpTokenizer();
          _cachedTokens = css::VariableData::Create(tokenizer.Tokens());
        }
        return _cachedTokens->Tokens();
      });
  }
}
