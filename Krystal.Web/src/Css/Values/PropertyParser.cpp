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

#include "Krystal.Web/Css/Values/PropertyParser.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Images/Computed/ImageWrapper.hpp"
#include "Krystal.Web/Css/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Internals/ParserFastPaths.hpp"
#include "Krystal.Web/Css/Internals/Rules/RuleType.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/PropertiesValuesApi/CustomPropertySyntax.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformFunction.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Transforms/TransformsParsing.hpp"
#include "Krystal.Web/Css/UI/InternalAutoBase.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Values/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Values/Internals/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/ResolutionDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Values/Parsing/TimeDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/Css/Variables/PendingSubstitution.hpp"
#include "Krystal.Web/Css/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Css/Variables/VariableParser.hpp"
#include "Krystal.Web/Css/Variables/VariableReference.hpp"

namespace krys::web::css
{
#pragma region Custom Properties

  namespace
  {
    /// @brief A value of one of the types a registered custom property's syntax can name.
    using CustomPropertyComponent =
      Variant<css::specified::LengthPercentage<>, css::specified::Length<>, css::specified::Number<>,
              css::specified::Integer<>, css::specified::Percentage<>, css::specified::Angle<>,
              css::specified::Time<>, css::specified::Resolution<>, css::specified::Image,
              css::specified::Color, css::specified::Url, CustomIdentifier, CSSOMString,
              css::specified::TransformFunction, css::specified::TransformList>;

    /// @brief The values of a registered custom property: one, or a list of them.
    struct CustomPropertyComponents
    {
      SmallList<CustomPropertyComponent, 1uz> Values;
      CustomPropertySyntax::Type Type {CustomPropertySyntax::Type::Unknown};
      CustomPropertySyntax::Multiplier Multiplier {CustomPropertySyntax::Multiplier::Single};
    };
  }

  KRYS_NODISCARD static Maybe<CustomPropertyComponents>
    ConsumeCustomPropertyValueWithSyntax(TokenRange &range, PropertyParserState &state,
                                         const CustomPropertySyntax &syntax) noexcept;

  KRYS_NODISCARD static Maybe<Variant<Ref<const css::computed::CustomProperty>, GlobalKeyword>>
    ConsumeTypedCustomPropertyValue(TokenRange &range, PropertyParserState &state,
                                    const CSSOMStringAtom &name, const CustomPropertySyntax &syntax,
                                    style::BuilderState &builderState) noexcept;

#pragma endregion

#pragma region Root Consumers

  // Style properties.
  KRYS_NODISCARD static bool ConsumeStyleProperty(TokenRange &, const ParserContext &, PropertyId,
                                                  IsImportant, RuleType, PropertyParserResult &) noexcept;

  // @font-face descriptors.
  // @font-palette-values descriptors.
  // @counter-style descriptors.
  // @keyframe descriptors.
  KRYS_NODISCARD static bool ConsumeKeyframeDescriptor(TokenRange &, const ParserContext &, PropertyId,
                                                       IsImportant, PropertyParserResult &) noexcept;

  // @property descriptors.
  // @position-try descriptors.
  KRYS_NODISCARD static bool ConsumePositionTryDescriptor(TokenRange &, const ParserContext &, PropertyId,
                                                          IsImportant, PropertyParserResult &) noexcept;

  // @function descriptors.
#pragma endregion

#pragma region GlobalKeyword Consumer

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
      result.AddProperty(autoProperties[index].WithValue(
        InternalAutoBase::Create(autoProperties[index], baseProperties[index])));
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
      case RuleType::Keyframe:
      {
        parseSuccess = ConsumeKeyframeDescriptor(range, context, property, important, result);
        break;
      }
      case RuleType::PositionTry:
      {
        parseSuccess = ConsumePositionTryDescriptor(range, context, property, important, result);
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

  Maybe<Property> PropertyParser::ParseStylePropertyLonghand(PropertyId property, const CSSOMString &string,
                                                             const ParserContext &context) noexcept
  {
    krys_debug_assert(!IsShorthand(property));

    if (string.empty())
    {
      return null;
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

  Maybe<Property> PropertyParser::ParseStylePropertyLonghand(PropertyId property, TokenRange range,
                                                             const ParserContext &context) noexcept
  {
    krys_debug_assert(!IsShorthand(property));

    range.DiscardWhitespace();

    if (auto keyword = ConsumeGlobalKeyword(range))
    {
      return Property(property, *keyword);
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
      return null;
    }

    return value;
  }

#pragma endregion

#pragma region Custom Properties

  Maybe<Variant<Ref<const css::computed::CustomProperty>, GlobalKeyword>>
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

  RefPtr<const css::computed::CustomProperty> PropertyParser::ParseTypedCustomPropertyInitialValue(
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
      *value,
      [](const Ref<const css::computed::CustomProperty> &resolved)
        -> RefPtr<const css::computed::CustomProperty> { return resolved; },
      [](const GlobalKeyword &) -> RefPtr<const css::computed::CustomProperty> { return nullptr; });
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
      CollectComputedStyleDependencies(dependencies, value);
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

    auto toComponent = [](auto value) -> Maybe<CustomPropertyComponent>
    {
      return value ? Maybe<CustomPropertyComponent> {krys::move(*value)} : null;
    };

    auto ConsumeSingleValue = [&](auto &range, auto &component) -> Maybe<CustomPropertyComponent>
    {
      switch (component.Type)
      {
        case CustomPropertySyntax::Type::Length:
        {
          return toComponent(parse_property::ConsumeSpecified<css::specified::Length<>>(range, state));
        }
        case CustomPropertySyntax::Type::LengthPercentage:
        {
          return toComponent(
            parse_property::ConsumeSpecified<css::specified::LengthPercentage<>>(range, state));
        }
        case CustomPropertySyntax::Type::CustomIdent:
        {
          if (auto identifier = parse_property::ConsumeCustomIdentRaw(range))
          {
            if (component.Ident == null || *identifier == component.Ident.View())
            {
              return CustomIdentifier {.Value = CSSOMStringAtom {*identifier}};
            }
          }

          return null;
        }
        case CustomPropertySyntax::Type::Percentage:
        {
          return toComponent(parse_property::ConsumeSpecified<css::specified::Percentage<>>(range, state));
        }
        case CustomPropertySyntax::Type::Integer:
        {
          return toComponent(parse_property::ConsumeSpecified<css::specified::Integer<>>(range, state));
        }
        case CustomPropertySyntax::Type::Number:
        {
          return toComponent(parse_property::ConsumeSpecified<css::specified::Number<>>(range, state));
        }
        case CustomPropertySyntax::Type::Angle:
        {
          return toComponent(parse_property::ConsumeSpecified<css::specified::Angle<>>(range, state));
        }
        case CustomPropertySyntax::Type::Time:
        {
          return toComponent(parse_property::ConsumeSpecified<css::specified::Time<>>(range, state));
        }
        case CustomPropertySyntax::Type::Resolution:
        {
          return toComponent(parse_property::ConsumeSpecified<css::specified::Resolution<>>(range, state));
        }
        case CustomPropertySyntax::Type::Color:
        {
          return toComponent(parse_property::ConsumeColor(range, state));
        }
        case CustomPropertySyntax::Type::Image:
        {
          return toComponent(parse_property::ConsumeImage(
            range, state,
            EnumSet<parse_property::AllowedImageType> {parse_property::AllowedImageType::UrlFunction,
                                                       parse_property::AllowedImageType::GeneratedImage}));
        }
        case CustomPropertySyntax::Type::Url:
        {
          return toComponent(parse_property::ConsumeUrl(range, state, {}));
        }
        case CustomPropertySyntax::Type::String:
        {
          if (range.Peek().Type() != TokenType::String)
          {
            return null;
          }
          return CustomPropertyComponent {CSSOMString(parse_property::ConsumeStringRaw(range))};
        }
        case CustomPropertySyntax::Type::TransformFunction:
        {
          return toComponent(parse_property::ConsumeTransformFunction(range, state));
        }
        case CustomPropertySyntax::Type::TransformList:
        {
          return toComponent(parse_property::ConsumeTransformList(range, state));
        }
        case CustomPropertySyntax::Type::Unknown:
        {
          return null;
        }
      }

      krys_debug_assert(false);
      return null;
    };

    auto ConsumeComponent = [&](auto &range, const auto &component) -> Maybe<CustomPropertyComponents>
    {
      using Multiplier = CustomPropertySyntax::Multiplier;
      CustomPropertyComponents components {{}, component.Type, component.Multiplier};
      do
      {
        auto value = ConsumeSingleValue(range, component);
        if (!value)
        {
          return null;
        }
        components.Values.push_back(krys::move(*value));
      } while (component.Multiplier == Multiplier::CommaList   ? parse_property::ConsumeComma(range)
               : component.Multiplier == Multiplier::SpaceList ? !range.IsAtEnd()
                                                               : false);
      return components;
    };

    for (auto &component : syntax.Definition)
    {
      if (auto components = ConsumeComponent(range, component); components && range.IsAtEnd())
      {
        return components;
      }

      range = rangeCopy;
    }

    return null;
  }

  Maybe<Variant<Ref<const css::computed::CustomProperty>, GlobalKeyword>>
    ConsumeTypedCustomPropertyValue(TokenRange &range, PropertyParserState &state,
                                    const CSSOMStringAtom &name, const CustomPropertySyntax &syntax,
                                    style::BuilderState &builderState) noexcept
  {
    if (syntax.IsUniversal())
    {
      return css::computed::CustomProperty::CreateForVariableData(name,
                                                                  VariableData::Create(range.ConsumeAll()));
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

    auto resolveSyntaxValue =
      [&](const CustomPropertyComponent &value) -> Maybe<css::computed::CustomProperty::Value>
    {
      return krys::SwitchOn(
        value, [](const CustomIdentifier &identifier) -> Maybe<css::computed::CustomProperty::Value>
        { return identifier; },
        [](const CSSOMString &string) -> Maybe<css::computed::CustomProperty::Value> { return string; },
        [&](const css::specified::Integer<> &integer) -> Maybe<css::computed::CustomProperty::Value>
        {
          return css::computed::Number<> {
            static_cast<double>(ConvertToComputed(integer, builderState).Value)};
        },
        [&](const css::specified::Image &image) -> Maybe<css::computed::CustomProperty::Value>
        {
          auto styleImage = builderState.CreateStyleImage(image);
          if (!styleImage)
          {
            return null;
          }
          Ref<StyleImage> created = krys::move(styleImage);
          return css::computed::ImageWrapper {krys::move(created)};
        },
        [](const css::specified::TransformList &) -> Maybe<css::computed::CustomProperty::Value>
        { return null; },
        [&](const css::specified::Color &color) -> Maybe<css::computed::CustomProperty::Value>
        { return ConvertToComputed<css::computed::Color>(color, builderState); },
        [&](const css::specified::Url &url) -> Maybe<css::computed::CustomProperty::Value>
        { return ConvertToComputed<css::computed::Url>(url, builderState); },
        [&](const css::specified::TransformFunction &function) -> Maybe<css::computed::CustomProperty::Value>
        { return ConvertToComputed<css::computed::TransformFunction>(function, builderState); },
        [&](const auto &typed) -> Maybe<css::computed::CustomProperty::Value>
        { return ConvertToComputed(typed, builderState); });
    };

    if (const auto *transformList = std::get_if<css::specified::TransformList>(&components->Values[0]))
    {
      auto syntaxValueList = css::computed::CustomProperty::ValueList {{}, ValueSeparator::Space};
      for (const auto &function : *transformList)
      {
        syntaxValueList.Values.push_back(
          ConvertToComputed<css::computed::TransformFunction>(function, builderState));
      }
      return css::computed::CustomProperty::CreateForValueList(name, krys::move(syntaxValueList));
    }

    if (components->Multiplier != CustomPropertySyntax::Multiplier::Single)
    {
      auto syntaxValueList = css::computed::CustomProperty::ValueList {
        {},
        components->Multiplier == CustomPropertySyntax::Multiplier::CommaList ? ValueSeparator::Comma
                                                                              : ValueSeparator::Space};
      for (const auto &listValue : components->Values)
      {
        auto syntaxValue = resolveSyntaxValue(listValue);
        if (!syntaxValue)
        {
          return std::nullopt;
        }
        syntaxValueList.Values.push_back(krys::move(*syntaxValue));
      }
      return css::computed::CustomProperty::CreateForValueList(name, krys::move(syntaxValueList));
    }

    auto syntaxValue = resolveSyntaxValue(components->Values[0]);
    if (!syntaxValue)
    {
      return std::nullopt;
    }

    return css::computed::CustomProperty::CreateForValue(name, krys::move(*syntaxValue));
  }

#pragma endregion

#pragma region Root Consumers

  bool ConsumeStyleProperty(TokenRange &range, const ParserContext &context, PropertyId property,
                            IsImportant important, RuleType ruleType, PropertyParserResult &result) noexcept
  {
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
      if (auto keyword = ConsumeGlobalKeyword(rangeCopy))
      {
        result.AddPropertyForAllLonghandsOfCurrentShorthand(state, *keyword);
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
          state, PendingSubstitution::Create(property, VariableReference::Create(originalRange, context)));
        return true;
      }
    }
    else
    {
      auto rangeCopy = range;
      if (auto keyword = ConsumeGlobalKeyword(rangeCopy))
      {
        result.AddProperty(Property(property, *keyword, important));
        range = rangeCopy;
        return true;
      }

      auto originalRange = range;

      auto parsedProperty = PropertyParsing::ParseStylePropertyLonghand(range, property, state);
      if (parsedProperty && range.IsAtEnd())
      {
        parsedProperty->SetImportant(important);
        result.AddProperty(krys::move(*parsedProperty));
        return true;
      }

      if (VariableParser::ContainsValidVariableReferences(originalRange, context))
      {
        result.AddProperty(Property(property, VariableReference::Create(originalRange, context), important));
        return true;
      }
    }

    return false;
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

#pragma endregion
}
