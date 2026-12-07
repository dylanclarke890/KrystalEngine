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

#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Css/Internals/ParserFastPaths.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Images/Computed/ImageWrapper.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Modules/PropertiesValuesApi/CustomPropertySyntax.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/TransformFunction.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Modules/Transforms/TransformsParsing.hpp"
#include "Krystal.Web/Css/Modules/UI/Specified/InternalAutoBase.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/ResolutionDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TimeDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Modules/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableParser.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Rules/RuleType.hpp"
#include "Krystal.Web/Css/Values/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/CustomPropertyValue.hpp"
#include "Krystal.Web/Css/Values/PendingSubstitutionValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/VariableReferenceValue.hpp"

namespace krys::web::css
{
#pragma region Custom Properties

  namespace
  {
    /// @brief The values of a registered custom property: one, or a list of them.
    struct CustomPropertyComponents
    {
      ValueListBuilder Values;
      CustomPropertySyntax::Type Type {CustomPropertySyntax::Type::Unknown};
      CustomPropertySyntax::Multiplier Multiplier {CustomPropertySyntax::Multiplier::Single};
    };
  }

  KRYS_NODISCARD static Maybe<CustomPropertyComponents>
    ConsumeCustomPropertyValueWithSyntax(TokenRange &range, PropertyParserState &state,
                                         const CustomPropertySyntax &syntax) noexcept;

  KRYS_NODISCARD static Maybe<Variant<Ref<const style::CustomProperty>, GlobalKeyword>>
    ConsumeTypedCustomPropertyValue(TokenRange &range, PropertyParserState &state,
                                    const CSSOMStringAtom &name, const CustomPropertySyntax &syntax,
                                    style::BuilderState &builderState) noexcept;

#pragma endregion

#pragma region Root Consumers

  // Style properties.
  KRYS_NODISCARD static bool ConsumeStyleProperty(TokenRange &, const ParserContext &, PropertyId,
                                                  IsImportant, RuleType, PropertyParserResult &) noexcept;

  // @font-face descriptors.
  KRYS_NODISCARD static bool ConsumeFontFaceDescriptor(TokenRange &, const ParserContext &, PropertyId,
                                                       PropertyParserResult &) noexcept;

  // @font-palette-values descriptors.
  KRYS_NODISCARD static bool ConsumeFontPaletteValuesDescriptor(TokenRange &, const ParserContext &,
                                                                PropertyId, PropertyParserResult &) noexcept;

  // @counter-style descriptors.
  KRYS_NODISCARD static bool ConsumeCounterStyleDescriptor(TokenRange &, const ParserContext &, PropertyId,
                                                           PropertyParserResult &) noexcept;

  // @keyframe descriptors.
  KRYS_NODISCARD static bool ConsumeKeyframeDescriptor(TokenRange &, const ParserContext &, PropertyId,
                                                       IsImportant, PropertyParserResult &) noexcept;

  // @property descriptors.
  KRYS_NODISCARD static bool ConsumePropertyDescriptor(TokenRange &, const ParserContext &, PropertyId,
                                                       PropertyParserResult &) noexcept;

  // @position-try descriptors.
  KRYS_NODISCARD static bool ConsumePositionTryDescriptor(TokenRange &, const ParserContext &, PropertyId,
                                                          IsImportant, PropertyParserResult &) noexcept;

  // @function descriptors.
  KRYS_NODISCARD static bool ConsumeFunctionDescriptor(TokenRange &, const ParserContext &, PropertyId,
                                                       PropertyParserResult &) noexcept;

#pragma endregion

#pragma region GlobalKeyword Consumer

  KRYS_NODISCARD static RefPtr<PrimitiveValue> ConsumeGlobalKeywordValue(TokenRange &range) noexcept
  {
    auto rangeCopy = range;
    auto valueId = rangeCopy.ConsumeIncludingWhitespace().ValueId();

    if (!rangeCopy.IsAtEnd())
    {
      return nullptr;
    }

    if (!IsGlobalKeyword(valueId))
    {
      return nullptr;
    }

    range = rangeCopy;
    return PrimitiveValue::Create(valueId);
  }

  KRYS_NODISCARD static Maybe<GlobalKeyword> ConsumeGlobalKeyword(TokenRange &range) noexcept
  {
    auto rangeCopy = range;
    auto valueId = rangeCopy.ConsumeIncludingWhitespace().ValueId();
    if (!rangeCopy.IsAtEnd())
    {
      return {};
    }

    auto keyword = ParseGlobalKeyword(valueId);
    if (!keyword)
    {
      return {};
    }

    range = rangeCopy;
    return keyword;
  }

#pragma endregion

#pragma region -internal-auto-base()

  KRYS_NODISCARD static bool ConsumeFunctionArgument(TokenRange &range, size_t index, PropertyId property,
                                                     PropertyParserState &state,
                                                     PropertyParserResult &result) noexcept
  {
    auto argument = parse_property::ConsumeArgument(range, index);
    if (!argument)
    {
      return false;
    }

    const auto &context = state.Context;
    auto important = state.Important;
    auto ruleType = state.CurrentRule;
    return ConsumeStyleProperty(*argument, context, property, important, ruleType, result);
  }

  KRYS_NODISCARD static bool ConsumeInternalAutoBaseFunction(TokenRange &range, PropertyId property,
                                                             PropertyParserState &state,
                                                             PropertyParserResult &result) noexcept
  {
    // -internal-auto-base() = -internal-auto-base( <auto value>, <base value> )

    if (!state.Context.cssInternalAutoBaseParsingEnabled)
    {
      return false;
    }

    if (range.Peek().FunctionId() != ValueId::InternalAutoBase)
    {
      return false;
    }

    auto args = parse_property::ConsumeFunction(range);

    ParsedPropertyList autoProperties;
    PropertyParserResult autoResult {autoProperties};

    if (!ConsumeFunctionArgument(args, 0, property, state, autoResult))
    {
      return false;
    }

    ParsedPropertyList baseProperties;
    PropertyParserResult baseResult {baseProperties};

    if (!ConsumeFunctionArgument(args, 1, property, state, baseResult))
    {
      return false;
    }

    if (autoProperties.size() != baseProperties.size())
    {
      return false;
    }

    for (size_t index = 0uz; index < autoProperties.size(); ++index)
    {
      Property &autoProperty = autoProperties[index];
      Property &baseProperty = baseProperties[index];

      auto value = TypedValue<css::specified::InternalAutoBase>::Create(
        {.Auto = ShareRef(autoProperty.Value()), .Base = ShareRef(baseProperty.Value())});
      result.AddProperty(Property(autoProperty.Metadata(), krys::move(value)));
    }

    return true;
  }

#pragma endregion

#pragma region Parser entry points

  bool PropertyParser::ParseValue(PropertyId property, IsImportant important, TokenRange range,
                                  const ParserContext &context, ParsedPropertyList &parsedProperties,
                                  RuleType ruleType) noexcept
  {
    auto initialParsedPropertiesSize = parsedProperties.size();

    range.DiscardWhitespace();

    PropertyParserResult result {parsedProperties};

    bool parseSuccess;
    switch (ruleType)
    {
      case RuleType::CounterStyle:
      {
        parseSuccess = ConsumeCounterStyleDescriptor(range, context, property, result);
        break;
      }
      case RuleType::FontFace:
      {
        parseSuccess = ConsumeFontFaceDescriptor(range, context, property, result);
        break;
      }
      case RuleType::FontPaletteValues:
      {
        parseSuccess = ConsumeFontPaletteValuesDescriptor(range, context, property, result);
        break;
      }
      case RuleType::Keyframe:
      {
        parseSuccess = ConsumeKeyframeDescriptor(range, context, property, important, result);
        break;
      }
      case RuleType::Property:
      {
        parseSuccess = ConsumePropertyDescriptor(range, context, property, result);
        break;
      }
      case RuleType::PositionTry:
      {
        parseSuccess = ConsumePositionTryDescriptor(range, context, property, important, result);
        break;
      }
      case RuleType::Function:
      {
        parseSuccess = ConsumeFunctionDescriptor(range, context, property, result);
        break;
      }
      default:
      {
        parseSuccess = ConsumeStyleProperty(range, context, property, important, ruleType, result);
        break;
      }
    }

    if (!parseSuccess)
    {
      parsedProperties.erase(parsedProperties.begin() + initialParsedPropertiesSize, parsedProperties.end());
    }

    return parseSuccess;
  }

  RefPtr<Value> PropertyParser::ParseStylePropertyLonghand(PropertyId property, const CSSOMString &string,
                                                           const ParserContext &context) noexcept
  {
    krys_debug_assert(!IsShorthand(property));

    if (string.empty())
    {
      return nullptr;
    }

    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::Style,
      .CurrentProperty = property,
      .Important = IsImportant::No,
    };

    if (auto value = ParserFastPaths::MaybeParseValue(property, string, state))
    {
      return value;
    }

    InputStream inputStream {string};
    Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    return ParseStylePropertyLonghand(property, tokenizer.Tokens(), context);
  }

  RefPtr<Value> PropertyParser::ParseStylePropertyLonghand(PropertyId property, TokenRange range,
                                                           const ParserContext &context) noexcept
  {
    krys_debug_assert(!IsShorthand(property));

    range.DiscardWhitespace();

    if (auto value = ConsumeGlobalKeywordValue(range))
    {
      return value;
    }

    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::Style,
      .CurrentProperty = property,
      .Important = IsImportant::No,
    };

    auto value = PropertyParsing::ParseStylePropertyLonghand(range, property, state);
    if (!value || !range.IsAtEnd())
    {
      return nullptr;
    }

    return value;
  }

  RefPtr<Value> PropertyParser::ParseCounterStyleDescriptor(PropertyId property, const CSSOMString &string,
                                                            const ParserContext &context) noexcept
  {
    InputStream inputStream {string};
    Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto range = tokenizer.Tokens();

    // Handle leading whitespace.
    range.DiscardWhitespace();

    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::CounterStyle,
      .CurrentProperty = property,
      .Important = IsImportant::No,
    };

    auto result = PropertyParsing::ParseCounterStyleDescriptor(range, property, state);

    // Handle trailing whitespace.
    range.DiscardWhitespace();
    if (!range.IsAtEnd())
    {
      return nullptr;
    }

    return result;
  }

#pragma endregion

#pragma region Custom Properties

  Maybe<Variant<Ref<const style::CustomProperty>, GlobalKeyword>>
    PropertyParser::ParseTypedCustomPropertyValue(const CSSOMStringAtom &name,
                                                  const CustomPropertySyntax &syntax, TokenRange range,
                                                  style::BuilderState &builderState,
                                                  const ParserContext &context) noexcept
  {
    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::Style,
      .CurrentProperty = PropertyId::Custom,
      .Important = IsImportant::No,
    };

    auto value = ConsumeTypedCustomPropertyValue(range, state, name, syntax, builderState);
    if (!value || !range.IsAtEnd())
    {
      return std::nullopt;
    }
    return value;
  }

  RefPtr<const style::CustomProperty> PropertyParser::ParseTypedCustomPropertyInitialValue(
    const CSSOMStringAtom &name, const CustomPropertySyntax &syntax, TokenRange range,
    style::BuilderState &builderState, const ParserContext &context) noexcept
  {
    if (syntax.IsUniversal())
    {
      return VariableParser::ParseInitialValueForUniversalSyntax(name, range);
    }

    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::Style,
      .CurrentProperty = PropertyId::Custom,
      .Important = IsImportant::No,
    };

    auto value = ConsumeTypedCustomPropertyValue(range, state, name, syntax, builderState);
    if (!value || !range.IsAtEnd())
    {
      return nullptr;
    }

    return krys::SwitchOn(
      *value, [](const Ref<const style::CustomProperty> &resolved) -> RefPtr<const style::CustomProperty>
      { return resolved; },
      [](const GlobalKeyword &) -> RefPtr<const style::CustomProperty> { return nullptr; });
  }

  ComputedStyleDependencies PropertyParser::CollectParsedCustomPropertyValueDependencies(
    const CustomPropertySyntax &syntax, TokenRange range, const ParserContext &context) noexcept
  {
    if (syntax.IsUniversal())
    {
      return {};
    }

    range.DiscardWhitespace();

    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::Style,
      .CurrentProperty = PropertyId::Custom,
      .Important = IsImportant::No,
    };

    auto components = ConsumeCustomPropertyValueWithSyntax(range, state, syntax);
    if (!components)
    {
      return {};
    }

    ComputedStyleDependencies dependencies;
    for (const auto &value : components->Values)
    {
      value->CollectComputedStyleDependencies(dependencies);
    }
    return dependencies;
  }

  bool PropertyParser::IsValidCustomPropertyValueForSyntax(const CustomPropertySyntax &syntax,
                                                           TokenRange range,
                                                           const ParserContext &context) noexcept
  {
    if (syntax.IsUniversal())
    {
      return true;
    }

    range.DiscardWhitespace();

    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::Style,
      .CurrentProperty = PropertyId::Custom,
      .Important = IsImportant::No,
    };

    return ConsumeCustomPropertyValueWithSyntax(range, state, syntax).has_value();
  }

  Maybe<GlobalKeyword> PropertyParser::ParseGlobalKeyword(TokenRange tokens) noexcept
  {
    return ConsumeGlobalKeyword(tokens);
  }

  Maybe<CustomPropertyComponents>
    ConsumeCustomPropertyValueWithSyntax(TokenRange &range, PropertyParserState &state,
                                         const CustomPropertySyntax &syntax) noexcept
  {
    krys_debug_assert(!syntax.IsUniversal());

    auto rangeCopy = range;

    auto ConsumeSingleValue = [&](auto &range, auto &component) -> RefPtr<Value>
    {
      switch (component.Type)
      {
        case CustomPropertySyntax::Type::Length:
        {
          return PrimitiveValueResolver<css::specified::Length<>>::ConsumeAndResolve(range, state);
        }
        case CustomPropertySyntax::Type::LengthPercentage:
        {
          return PrimitiveValueResolver<css::specified::LengthPercentage<>>::ConsumeAndResolve(range, state);
        }
        case CustomPropertySyntax::Type::CustomIdent:
        {
          if (RefPtr value = parse_property::ConsumeCustomIdent(range))
          {
            if (component.Ident == null || value->StringValue() == component.Ident.View())
            {
              return value;
            }
          }

          return nullptr;
        }
        case CustomPropertySyntax::Type::Percentage:
        {
          return PrimitiveValueResolver<css::specified::Percentage<>>::ConsumeAndResolve(range, state);
        }
        case CustomPropertySyntax::Type::Integer:
        {
          return PrimitiveValueResolver<css::specified::Integer<>>::ConsumeAndResolve(range, state);
        }
        case CustomPropertySyntax::Type::Number:
        {
          return PrimitiveValueResolver<css::specified::Number<>>::ConsumeAndResolve(range, state);
        }
        case CustomPropertySyntax::Type::Angle:
        {
          return PrimitiveValueResolver<css::specified::Angle<>>::ConsumeAndResolve(range, state);
        }
        case CustomPropertySyntax::Type::Time:
        {
          return PrimitiveValueResolver<css::specified::Time<>>::ConsumeAndResolve(range, state);
        }
        case CustomPropertySyntax::Type::Resolution:
        {
          return PrimitiveValueResolver<css::specified::Resolution<>>::ConsumeAndResolve(range, state);
        }
        case CustomPropertySyntax::Type::Color:
        {
          return parse_property::ConsumeColor(range, state);
        }
        case CustomPropertySyntax::Type::Image:
        {
          return parse_property::ConsumeImage(
            range, state,
            EnumSet<parse_property::AllowedImageType> {parse_property::AllowedImageType::UrlFunction,
                                                       parse_property::AllowedImageType::GeneratedImage});
        }
        case CustomPropertySyntax::Type::Url:
        {
          return parse_property::ConsumeUrl(range, state, {});
        }
        case CustomPropertySyntax::Type::String:
        {
          return parse_property::ConsumeString(range);
        }
        case CustomPropertySyntax::Type::TransformFunction:
        {
          return parse_property::ConsumeTransformFunction(range, state);
        }
        case CustomPropertySyntax::Type::TransformList:
        {
          return parse_property::ConsumeTransformList(range, state);
        }
        case CustomPropertySyntax::Type::Unknown:
        {
          return nullptr;
        }
      }

      krys_debug_assert(false);
      return nullptr;
    };

    auto ConsumeComponent = [&](auto &range, const auto &component) -> Maybe<ValueListBuilder>
    {
      auto ConsumeItem = [&](auto &range)
      {
        return ConsumeSingleValue(range, component);
      };
      switch (component.Multiplier)
      {
        case CustomPropertySyntax::Multiplier::Single:
        {
          auto value = ConsumeItem(range);
          return value ? Maybe<ValueListBuilder> {ValueListBuilder {Ref<Value> {krys::move(value)}}} : null;
        }
        case CustomPropertySyntax::Multiplier::CommaList:
        {
          return parse_property::ConsumeListSeparatedByIntoBuilder<',', parse_property::OneOrMore>(
            range, ConsumeItem);
        }
        case CustomPropertySyntax::Multiplier::SpaceList:
        {
          return parse_property::ConsumeListSeparatedByIntoBuilder<' ', parse_property::OneOrMore>(
            range, ConsumeItem);
        }
      }

      krys_debug_assert(false);
      return null;
    };

    for (auto &component : syntax.Definition)
    {
      if (auto values = ConsumeComponent(range, component))
      {
        if (range.IsAtEnd())
        {
          return CustomPropertyComponents {krys::move(*values), component.Type, component.Multiplier};
        }
      }

      range = rangeCopy;
    }

    return null;
  }

  Maybe<Variant<Ref<const style::CustomProperty>, GlobalKeyword>>
    ConsumeTypedCustomPropertyValue(TokenRange &range, PropertyParserState &state,
                                    const CSSOMStringAtom &name, const CustomPropertySyntax &syntax,
                                    style::BuilderState &builderState) noexcept
  {
    if (syntax.IsUniversal())
    {
      return style::CustomProperty::CreateForVariableData(name, VariableData::Create(range.ConsumeAll()));
    }

    range.DiscardWhitespace();

    if (auto keyword = ConsumeGlobalKeyword(range))
    {
      return *keyword;
    }

    auto components = ConsumeCustomPropertyValueWithSyntax(range, state, syntax);
    if (!components)
    {
      return std::nullopt;
    }

    auto resolveSyntaxValue = [&](const Value &value) -> Maybe<style::CustomProperty::Value>
    {
      switch (components->Type)
      {
        case CustomPropertySyntax::Type::LengthPercentage:
          return style::ConvertCSSValueToStyle<css::computed::LengthPercentage<>>(
            builderState, Downcast<PrimitiveValue>(value));
        case CustomPropertySyntax::Type::Length:
          return style::ConvertCSSValueToStyle<css::computed::Length<>>(builderState,
                                                                        Downcast<PrimitiveValue>(value));
        case CustomPropertySyntax::Type::Integer:
        case CustomPropertySyntax::Type::Number:
          return style::ConvertCSSValueToStyle<css::computed::Number<>>(builderState,
                                                                        Downcast<PrimitiveValue>(value));
        case CustomPropertySyntax::Type::Percentage:
          return style::ConvertCSSValueToStyle<css::computed::Percentage<>>(builderState,
                                                                            Downcast<PrimitiveValue>(value));
        case CustomPropertySyntax::Type::Angle:
          return style::ConvertCSSValueToStyle<css::computed::Angle<>>(builderState,
                                                                       Downcast<PrimitiveValue>(value));
        case CustomPropertySyntax::Type::Time:
          return style::ConvertCSSValueToStyle<css::computed::Time<>>(builderState,
                                                                      Downcast<PrimitiveValue>(value));
        case CustomPropertySyntax::Type::Resolution:
          return style::ConvertCSSValueToStyle<css::computed::Resolution<>>(builderState,
                                                                            Downcast<PrimitiveValue>(value));
        case CustomPropertySyntax::Type::Color:
          return style::ConvertCSSValueToStyle<css::computed::Color>(builderState, value);
        case CustomPropertySyntax::Type::Image:
        {
          auto styleImage = builderState.CreateStyleImage(value);
          if (!styleImage)
          {
            return std::nullopt;
          }
          Ref<StyleImage> image = krys::move(styleImage);
          return css::computed::ImageWrapper {krys::move(image)};
        }
        case CustomPropertySyntax::Type::Url:
          return style::ConvertToStyle(Downcast<TypedValue<css::specified::Url>>(value).Get(), builderState);
        case CustomPropertySyntax::Type::CustomIdent:
          return CustomIdentifier {CSSOMStringAtom {Downcast<PrimitiveValue>(value).StringValue()}};
        case CustomPropertySyntax::Type::String: return Downcast<PrimitiveValue>(value).StringValue();
        case CustomPropertySyntax::Type::TransformFunction:
          return style::ConvertToStyle(Downcast<TypedValue<css::specified::TransformFunction>>(value).Get(),
                                       builderState);
        case CustomPropertySyntax::Type::TransformList:
        case CustomPropertySyntax::Type::Unknown:       return std::nullopt;
      }
      krys_debug_assert(false);
      return std::nullopt;
    };

    if (const auto *transformList =
          DynamicDowncast<TypedValue<css::specified::TransformList>>(*components->Values[0]))
    {
      auto syntaxValueList = style::CustomProperty::ValueList {{}, ValueSeparator::Space};
      for (const auto &function : transformList->Get())
      {
        syntaxValueList.Values.push_back(style::ConvertToStyle(function, builderState));
      }
      return style::CustomProperty::CreateForValueList(name, krys::move(syntaxValueList));
    }

    if (components->Multiplier != CustomPropertySyntax::Multiplier::Single)
    {
      auto syntaxValueList = style::CustomProperty::ValueList {
        {},
        components->Multiplier == CustomPropertySyntax::Multiplier::CommaList ? ValueSeparator::Comma
                                                                              : ValueSeparator::Space};
      for (const auto &listValue : components->Values)
      {
        auto syntaxValue = resolveSyntaxValue(*listValue);
        if (!syntaxValue)
        {
          return std::nullopt;
        }
        syntaxValueList.Values.push_back(krys::move(*syntaxValue));
      }
      return style::CustomProperty::CreateForValueList(name, krys::move(syntaxValueList));
    }

    auto syntaxValue = resolveSyntaxValue(*components->Values[0]);
    if (!syntaxValue)
    {
      return std::nullopt;
    }

    return style::CustomProperty::CreateForValue(name, krys::move(*syntaxValue));
  }

#pragma endregion

#pragma region Root Consumers

  bool ConsumeStyleProperty(TokenRange &range, const ParserContext &context, PropertyId property,
                            IsImportant important, RuleType ruleType, PropertyParserResult &result) noexcept
  {
    if (IsDescriptorOnly(property))
    {
      return false;
    }

    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = ruleType,
      .CurrentProperty = property,
      .Important = important,
    };

    if (ConsumeInternalAutoBaseFunction(range, property, state, result))
    {
      return true;
    }

    if (IsShorthand(property))
    {
      auto rangeCopy = range;
      if (RefPtr keywordValue = ConsumeGlobalKeywordValue(rangeCopy))
      {
        result.AddPropertyForAllLonghandsOfCurrentShorthand(state, krys::move(keywordValue));
        range = rangeCopy;
        return true;
      }

      auto originalRange = range;

      if (PropertyParsing::ParseStylePropertyShorthand(range, property, state, result))
      {
        return true;
      }

      if (VariableParser::ContainsValidVariableReferences(originalRange, context))
      {
        result.AddPropertyForAllLonghandsOfCurrentShorthand(
          state,
          PendingSubstitutionValue::Create(property, VariableReferenceValue::Create(originalRange, context)));
        return true;
      }
    }
    else
    {
      auto rangeCopy = range;
      if (RefPtr keywordValue = ConsumeGlobalKeywordValue(rangeCopy))
      {
        result.AddProperty(state, property, PropertyId::Invalid, krys::move(keywordValue), important);
        range = rangeCopy;
        return true;
      }

      auto originalRange = range;

      RefPtr parsedValue = PropertyParsing::ParseStylePropertyLonghand(range, property, state);
      if (parsedValue && range.IsAtEnd())
      {
        result.AddProperty(state, property, PropertyId::Invalid, krys::move(parsedValue), important);
        return true;
      }

      if (VariableParser::ContainsValidVariableReferences(originalRange, context))
      {
        result.AddProperty(state, property, PropertyId::Invalid,
                           VariableReferenceValue::Create(originalRange, context), important);
        return true;
      }
    }

    return false;
  }

  bool ConsumeFontFaceDescriptor(TokenRange &range, const ParserContext &context, PropertyId property,
                                 PropertyParserResult &result) noexcept
  {
    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::FontFace,
      .CurrentProperty = property,
      .Important = IsImportant::No,
    };

    RefPtr parsedValue = PropertyParsing::ParseFontFaceDescriptor(range, property, state);
    if (!parsedValue || !range.IsAtEnd())
    {
      return false;
    }

    result.AddProperty(state, property, PropertyId::Invalid, krys::move(parsedValue), IsImportant::No);
    return true;
  }

  bool ConsumeFontPaletteValuesDescriptor(TokenRange &range, const ParserContext &context,
                                          PropertyId property, PropertyParserResult &result) noexcept
  {
    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::FontPaletteValues,
      .CurrentProperty = property,
      .Important = IsImportant::No,
    };

    RefPtr parsedValue = PropertyParsing::ParseFontPaletteValuesDescriptor(range, property, state);
    if (!parsedValue || !range.IsAtEnd())
    {
      return false;
    }

    result.AddProperty(state, property, PropertyId::Invalid, krys::move(parsedValue), IsImportant::No);
    return true;
  }

  bool ConsumeCounterStyleDescriptor(TokenRange &range, const ParserContext &context, PropertyId property,
                                     PropertyParserResult &result) noexcept
  {
    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::CounterStyle,
      .CurrentProperty = property,
      .Important = IsImportant::No,
    };

    RefPtr parsedValue = PropertyParsing::ParseCounterStyleDescriptor(range, property, state);
    if (!parsedValue || !range.IsAtEnd())
    {
      return false;
    }

    result.AddProperty(state, property, PropertyId::Invalid, krys::move(parsedValue), IsImportant::No);
    return true;
  }

  bool ConsumeKeyframeDescriptor(TokenRange &range, const ParserContext &context, PropertyId property,
                                 IsImportant important, PropertyParserResult &result) noexcept
  {
    // https://www.w3.org/TR/css-animations-1/#keyframes
    // The <declaration-list> inside of <keyframe-block> accepts any CSS property except those
    // defined in this specification, but does accept the animation-timing-function property and
    // interprets it specially.
    switch (property)
    {
      case PropertyId::Animation:
      case PropertyId::AnimationDelay:
      case PropertyId::AnimationDirection:
      case PropertyId::AnimationDuration:
      case PropertyId::AnimationFillMode:
      case PropertyId::AnimationIterationCount:
      case PropertyId::AnimationName:
      case PropertyId::AnimationPlayState:      return false;
      default:                                  return ConsumeStyleProperty(range, context, property, important, RuleType::Keyframe, result);
    }
  }

  bool ConsumePropertyDescriptor(TokenRange &range, const ParserContext &context, PropertyId property,
                                 PropertyParserResult &result) noexcept
  {
    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::Property,
      .CurrentProperty = property,
      .Important = IsImportant::No,
    };

    RefPtr parsedValue = PropertyParsing::ParsePropertyDescriptor(range, property, state);
    if (!parsedValue || !range.IsAtEnd())
    {
      return false;
    }

    result.AddProperty(state, property, PropertyId::Invalid, krys::move(parsedValue), IsImportant::No);
    return true;
  }

  // Checks whether a CSS property is allowed in @position-try.
  KRYS_NODISCARD static bool PropertyAllowedInPositionTryRule(PropertyId property) noexcept
  {
    return IsInsetProperty(property) || IsMarginProperty(property) || IsSizingProperty(property)
           || property == PropertyId::AlignSelf || property == PropertyId::JustifySelf
           || property == PropertyId::PlaceSelf || property == PropertyId::PositionAnchor
           || property == PropertyId::PositionArea;
  }

  bool ConsumePositionTryDescriptor(TokenRange &range, const ParserContext &context, PropertyId property,
                                    IsImportant important, PropertyParserResult &result) noexcept
  {
    // Per spec, !important is not allowed and makes the whole declaration invalid.
    if (important == IsImportant::Yes)
    {
      return false;
    }

    if (!PropertyAllowedInPositionTryRule(property))
    {
      return false;
    }

    return ConsumeStyleProperty(range, context, property, important, RuleType::PositionTry, result);
  }

  bool ConsumeFunctionDescriptor(TokenRange &range, const ParserContext &context, PropertyId property,
                                 PropertyParserResult &result) noexcept
  {
    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = RuleType::Function,
      .CurrentProperty = property,
      .Important = IsImportant::No,
    };

    RefPtr parsedValue = PropertyParsing::ParseFunctionDescriptor(range, property, state);
    if (!parsedValue || !range.IsAtEnd())
    {
      return false;
    }

    result.AddProperty(state, property, PropertyId::Invalid, krys::move(parsedValue), IsImportant::No);
    return true;
  }

#pragma endregion
}
