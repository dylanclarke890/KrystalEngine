/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER “AS IS” AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/Css/TypedOM/CSSStyleValueFactory.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Css/Borders/Specified/BoxShadow.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/Css/CSSOM/TypedNumber.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/Parser.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextShadow.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/TypedOM/CSSImageValue.hpp"
#include "Krystal.Web/Css/TypedOM/CSSKeywordValue.hpp"
#include "Krystal.Web/Css/TypedOM/CSSUnitValue.hpp"
#include "Krystal.Web/Css/TypedOM/CSSUnparsedValue.hpp"
#include "Krystal.Web/Css/TypedOM/Transform/CSSTransformValue.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordLookup.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Css/Variables/PendingSubstitution.hpp"
#include "Krystal.Web/Css/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Css/Variables/VariableData.hpp"
#include "Krystal.Web/Css/Variables/VariableReference.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD Ref<CSSStyleValue> ReifyKeyword(css::KeywordId keyword) noexcept
    {
      return CSSKeywordValue::RectifyKeywordish(CSSOMString(ToString(keyword)));
    }

    KRYS_NODISCARD bool IsIdentifier(CSSOMStringView text) noexcept
    {
      css::InputStream input {text};
      css::Tokenizer tokenizer(input);
      std::ignore = tokenizer.PumpTokenizer();
      auto tokens = tokenizer.Tokens();
      return tokens.Consume().Type() == css::TokenType::Ident && tokens.IsAtEnd();
    }

    /// @brief The image that is @p property's only value, or null.
    KRYS_NODISCARD const css::specified::Image *ImageOf(const css::Property &property) noexcept
    {
      const auto *image = property.TryGet<css::specified::ImageOrNone>();
      const auto *images = property.TryGet<css::CommaSeparated<SmallList<css::specified::ImageOrNone, 0>>>();
      if (images && images->size() == 1uz)
      {
        image = &(*images)[0];
      }
      return image ? std::get_if<css::specified::Image>(image) : nullptr;
    }

    KRYS_NODISCARD ExceptionOr<Maybe<css::Property>>
      ExtractValue(Document &document, css::PropertyId property, CSSOMStringView cssText) noexcept
    {
      auto declaration = css::MutableStyleProperties::Create();
      if (css::Parser::ParseValue(*declaration, property, cssText, css::IsImportant::Yes,
                                  css::ParserContext(document))
          == css::Parser::ParseResult::Error)
      {
        return Exception {ExceptionCode::TypeError};
      }
      return declaration->GetProperty(property);
    }

    KRYS_NODISCARD ExceptionOr<RefPtr<CSSStyleValue>>
      ExtractShorthandValues(Document &document, css::PropertyId property, CSSOMStringView cssText) noexcept
    {
      auto declaration = css::MutableStyleProperties::Create();
      if (css::Parser::ParseValue(*declaration, property, cssText, css::IsImportant::Yes,
                                  css::ParserContext(document))
          == css::Parser::ParseResult::Error)
      {
        return Exception {ExceptionCode::TypeError};
      }
      return CSSStyleValueFactory::ConstructStyleValueForShorthandSerialisation(
        declaration->GetPropertyValue(property));
    }

    KRYS_NODISCARD Ref<CSSUnparsedValue> ExtractCustomValues(CSSOMStringView cssText) noexcept
    {
      css::InputStream input {cssText};
      css::Tokenizer tokenizer(input);
      std::ignore = tokenizer.PumpTokenizer();
      return CSSUnparsedValue::Create(tokenizer.Tokens());
    }
  }

  RefPtr<CSSStyleValue> CSSStyleValueFactory::ConstructStyleValueForShorthandSerialisation(
    const CSSOMString &serialisation) noexcept
  {
    if (serialisation.empty())
    {
      return nullptr;
    }

    if (serialisation.contains(u8"var("))
    {
      return ExtractCustomValues(serialisation);
    }
    return CSSStyleValue::Create(serialisation);
  }

  ExceptionOr<List<Ref<CSSStyleValue>>> CSSStyleValueFactory::ParseStyleValue(Document &document,
                                                                              CSSOMStringView property,
                                                                              CSSOMStringView cssText,
                                                                              bool parseMultiple) noexcept
  {
    // @see https://drafts.css-houdini.org/css-typed-om/#parse-a-cssstylevalue
    if (cssText.empty())
    {
      return Exception {ExceptionCode::TypeError};
    }

    // A custom property's value is its tokens, with the variable references among them.
    if (css::IsCustomPropertyName(property))
    {
      return List<Ref<CSSStyleValue>> {ExtractCustomValues(cssText)};
    }

    // 1. If property is not a custom property name string, set property to property ASCII lowercased.
    // 2. If property is not a valid CSS property, throw a TypeError.
    auto propertyId = css::PropertyIdFromName(text::ToASCIILower(property));
    if (propertyId == css::PropertyId::Invalid)
    {
      return Exception {ExceptionCode::TypeError};
    }

    // A shorthand's value is its serialisation.
    if (IsShorthand(propertyId))
    {
      auto result = ExtractShorthandValues(document, propertyId, cssText);
      if (result.HasException())
      {
        return result.ReleaseException();
      }
      auto value = result.ReleaseValue();
      if (!value)
      {
        return List<Ref<CSSStyleValue>> {};
      }
      Ref<CSSStyleValue> nonNullValue = krys::move(value);
      return List<Ref<CSSStyleValue>> {krys::move(nonNullValue)};
    }

    // 3. Attempt to parse cssText according to property's grammar. If this fails, throw a TypeError.
    //    Otherwise, let whatToReturn be the result.
    auto result = ExtractValue(document, propertyId, cssText);
    if (result.HasException())
    {
      return result.ReleaseException();
    }

    // 4. Subdivide into iterations whatToReturn, and set whatToReturn to the result.
    // @see https://drafts.css-houdini.org/css-typed-om/#subdivide-into-iterations
    SmallList<css::Property, 2uz> values;
    if (auto value = result.ReleaseValue())
    {
      if (css::IsListValuedProperty(propertyId))
      {
        values = value->Items();
      }
      else
      {
        values.push_back(krys::move(*value));
      }
    }

    // 5. For each value in whatToReturn, reify it as a CSSStyleValue.
    // 6. If parseMultiple is false, return whatToReturn[0]. Otherwise, return whatToReturn.
    List<Ref<CSSStyleValue>> results;
    for (const auto &value : values)
    {
      auto reified = ReifyValue(document, value);
      if (reified.HasException())
      {
        return reified.ReleaseException();
      }
      results.push_back(reified.ReleaseValue());

      if (!parseMultiple)
      {
        break;
      }
    }

    return results;
  }

  ExceptionOr<RefPtr<CSSNumericValue>>
    CSSStyleValueFactory::ReifyNumber(const css::ValueNumber &number) noexcept
  {
    // @see https://drafts.css-houdini.org/css-typed-om/#reify-a-math-expression
    if (number.Calc)
    {
      auto result = CSSNumericValue::ReifyMathExpression(number.Calc->GetTree());
      if (result.HasException())
      {
        return result.ReleaseException();
      }
      return RefPtr<CSSNumericValue>(result.ReleaseValue());
    }

    // @see https://drafts.css-houdini.org/css-typed-om/#reify-a-numeric-value
    auto type = number.Unit;
    switch (type)
    {
      case css::UnitType::Number:
      case css::UnitType::Integer:
      {
        return RefPtr<CSSNumericValue>(CSSUnitValue::Create(number.Value, css::UnitType::Number));
      }
      case css::UnitType::Percentage:
      {
        return RefPtr<CSSNumericValue>(CSSUnitValue::Create(number.Value, css::UnitType::Percentage));
      }
      default:
      {
        break;
      }
    }
    // A dimension: a unit the Typed OM can name.
    auto unit = css::UnitTypeString(type);
    if (unit.empty() || css::ParseUnitType(unit) != type)
    {
      return RefPtr<CSSNumericValue> {};
    }
    return RefPtr<CSSNumericValue>(CSSUnitValue::Create(number.Value, type));
  }

  ExceptionOr<Ref<CSSStyleValue>> CSSStyleValueFactory::ReifyValue(Document &document,
                                                                   const css::Property &property) noexcept
  {
    // @see https://drafts.css-houdini.org/css-typed-om/#reify-as-a-cssstylevalue
    // A list-valued property's list is its first item.
    if (property.IsList() && property.ItemCount() > 1uz && css::IsListValuedProperty(property.Id()))
    {
      return ReifyValue(document, property.Item(0uz));
    }

    auto text = property.CssText();

    // @see https://drafts.css-houdini.org/css-typed-om/#reify-ident
    if (property.IsKeywordId())
    {
      return Ref<CSSStyleValue>(CSSKeywordValue::RectifyKeywordish(krys::move(text)));
    }

    // @see https://drafts.css-houdini.org/css-typed-om/#reify-a-list-of-component-values
    auto unparsed = [](const css::VariableData &data)
    {
      return Ref<CSSStyleValue>(CSSUnparsedValue::Create(data.TokenRange()));
    };
    if (const auto *reference = property.TryVariableReference())
    {
      return unparsed(reference->Data());
    }
    if (const auto *substitution = property.TryPendingSubstitution())
    {
      return unparsed(substitution->ShorthandValue().Data());
    }
    if (const auto *customProperty = property.TryGet<css::specified::CustomProperty>())
    {
      return krys::SwitchOn(
        customProperty->Value,
        [&](const Ref<css::VariableReference> &reference) { return unparsed(reference->Data()); },
        [&](const Ref<css::VariableData> &data) { return unparsed(*data); },
        [](css::GlobalKeyword keyword) { return ReifyKeyword(css::ToKeywordId(keyword)); });
    }

    if (auto number = property.Number())
    {
      auto numeric = ReifyNumber(*number);
      if (numeric.HasException())
      {
        return numeric.ReleaseException();
      }
      if (auto numericValue = numeric.ReleaseValue())
      {
        return Ref<CSSStyleValue>(ShareRef(*numericValue));
      }
    }
    if (const auto *image = ImageOf(property))
    {
      return Ref<CSSStyleValue>(CSSImageValue::Create(*image, document));
    }
    if (const auto *transform = property.TryGet<css::specified::Transform>())
    {
      // `none` was reified as a keyword.
      auto transformValue = CSSTransformValue::Create(std::get<css::specified::TransformList>(*transform));
      if (transformValue.HasException())
      {
        return transformValue.ReleaseException();
      }
      return Ref<CSSStyleValue>(transformValue.ReleaseValue());
    }

    // @see https://drafts.css-houdini.org/css-typed-om/#reify-ident
    if (property.HasSpecified() && !property.TryGet<css::specified::Color>() && IsIdentifier(text))
    {
      return Ref<CSSStyleValue>(CSSKeywordValue::RectifyKeywordish(krys::move(text)));
    }

    return property.HasSpecified() ? CSSStyleValue::Create(property)
                                   : CSSStyleValue::Create(krys::move(text));
  }

  RefPtr<CSSStyleValue>
    CSSStyleValueFactory::ReifyCustomProperty(Document &document,
                                              const css::computed::CustomProperty &property,
                                              const css::ComputedStyle &style) noexcept
  {
    auto textOf = [&]
    {
      return property.PropertyValueSerialisation(style);
    };
    auto reify = [&](const css::computed::CustomPropertyValue &value) -> RefPtr<CSSStyleValue>
    {
      return value.SwitchOn(
        [&]<css::computed::Numeric TNumeric>(const TNumeric &numeric) -> RefPtr<CSSStyleValue>
        {
          auto number = css::TypedNumber(css::ToSpecified(numeric));
          auto reified = number ? ReifyNumber(*number) : RefPtr<CSSNumericValue> {};
          auto numericValue = reified.HasException() ? nullptr : reified.ReleaseValue();
          return numericValue ? RefPtr<CSSStyleValue> {krys::move(numericValue)}
                              : RefPtr<CSSStyleValue> {CSSStyleValue::Create(textOf())};
        },
        [&](const css::computed::ImageWrapper &image) -> RefPtr<CSSStyleValue>
        { return CSSImageValue::Create(image.Value->ToSpecified(style), document); },
        [&](const css::CustomIdentifier &) -> RefPtr<CSSStyleValue>
        { return CSSKeywordValue::RectifyKeywordish(textOf()); },
        [&](const auto &) -> RefPtr<CSSStyleValue> { return CSSStyleValue::Create(textOf()); });
    };

    return krys::SwitchOn(
      property.GetValue(),
      [](const css::computed::CustomProperty::GuaranteedInvalid &) -> RefPtr<CSSStyleValue>
      { return nullptr; }, [](const Ref<css::VariableData> &data) -> RefPtr<CSSStyleValue>
      { return CSSUnparsedValue::Create(data->TokenRange()); },
      [&](const css::computed::CustomPropertyValue &value) { return reify(value); },
      [&](const css::computed::CustomPropertyValueList &list) -> RefPtr<CSSStyleValue>
      {
        return list.Values.size() == 1uz ? reify(list.Values[0])
                                         : RefPtr<CSSStyleValue> {CSSStyleValue::Create(textOf())};
      });
  }

  ExceptionOr<List<Ref<CSSStyleValue>>>
    CSSStyleValueFactory::ListFromStyleValuesOrStrings(Document &document, CSSOMStringView property,
                                                       List<CSSStyleValueOrString> values) noexcept
  {
    List<Ref<CSSStyleValue>> styleValues;
    for (auto &value : values)
    {
      if (auto *styleValue = std::get_if<RefPtr<CSSStyleValue>>(&value))
      {
        krys_assert(*styleValue);
        styleValues.emplace_back(krys::move(*styleValue));
        continue;
      }
      auto result = ParseStyleValue(document, property, std::get<CSSOMString>(value), true);
      if (result.HasException())
      {
        return result.ReleaseException();
      }
      for (auto &parsed : result.ReleaseValue())
      {
        styleValues.push_back(krys::move(parsed));
      }
    }
    return styleValues;
  }
}
