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

#include "Krystal.Web/Css/PropertiesValuesApi/CustomPropertyParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Images/Computed/ImageWrapper.hpp"
#include "Krystal.Web/Css/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/PropertiesValuesApi/CustomPropertySyntax.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformFunction.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Transforms/TransformsParsing.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Values/Internals/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParser.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/Css/Variables/VariableData.hpp"
#include "Krystal.Web/Css/Variables/VariableParser.hpp"

namespace krys::web::css
{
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

    /// @return The values that all of @p tokens are, or null if they don't match @p syntax.
    KRYS_NODISCARD Maybe<CustomPropertyComponents> ParseComponents(const CustomPropertySyntax &syntax,
                                                                   TokenRange tokens,
                                                                   const ParserContext &context) noexcept
    {
      krys_debug_assert(!syntax.IsUniversal());

      PropertyParserState state {.Context = context, .CurrentProperty = PropertyId::Custom};
      tokens.DiscardWhitespace();

      auto toComponent = [](auto value) -> Maybe<CustomPropertyComponent>
      {
        return value ? Maybe<CustomPropertyComponent> {krys::move(*value)} : null;
      };

      auto consumeSingleValue = [&](TokenRange &range,
                                    const auto &component) -> Maybe<CustomPropertyComponent>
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

      auto consumeComponent = [&](TokenRange &range, const auto &component) -> Maybe<CustomPropertyComponents>
      {
        using Multiplier = CustomPropertySyntax::Multiplier;
        CustomPropertyComponents components {{}, component.Type, component.Multiplier};
        do
        {
          auto value = consumeSingleValue(range, component);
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

      for (const auto &component : syntax.Definition)
      {
        auto range = tokens;
        if (auto components = consumeComponent(range, component); components && range.IsAtEnd())
        {
          return components;
        }
      }

      return null;
    }

    /// @return The computed value, or null if an image couldn't be created.
    KRYS_NODISCARD RefPtr<const css::computed::CustomProperty>
      ComputeComponents(const CSSOMStringAtom &name, const CustomPropertyComponents &components,
                        style::BuilderState &builderState) noexcept
    {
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
          [&](
            const css::specified::TransformFunction &function) -> Maybe<css::computed::CustomProperty::Value>
          { return ConvertToComputed<css::computed::TransformFunction>(function, builderState); },
          [&](const auto &typed) -> Maybe<css::computed::CustomProperty::Value>
          { return ConvertToComputed(typed, builderState); });
      };

      if (const auto *transformList = std::get_if<css::specified::TransformList>(&components.Values[0]))
      {
        auto syntaxValueList = css::computed::CustomProperty::ValueList {{}, ValueSeparator::Space};
        for (const auto &function : *transformList)
        {
          syntaxValueList.Values.push_back(
            ConvertToComputed<css::computed::TransformFunction>(function, builderState));
        }
        return css::computed::CustomProperty::CreateForValueList(name, krys::move(syntaxValueList));
      }

      if (components.Multiplier != CustomPropertySyntax::Multiplier::Single)
      {
        auto syntaxValueList = css::computed::CustomProperty::ValueList {
          {},
          components.Multiplier == CustomPropertySyntax::Multiplier::CommaList ? ValueSeparator::Comma
                                                                               : ValueSeparator::Space};
        for (const auto &listValue : components.Values)
        {
          auto syntaxValue = resolveSyntaxValue(listValue);
          if (!syntaxValue)
          {
            return nullptr;
          }
          syntaxValueList.Values.push_back(krys::move(*syntaxValue));
        }
        return css::computed::CustomProperty::CreateForValueList(name, krys::move(syntaxValueList));
      }

      auto syntaxValue = resolveSyntaxValue(components.Values[0]);
      if (!syntaxValue)
      {
        return nullptr;
      }

      return css::computed::CustomProperty::CreateForValue(name, krys::move(*syntaxValue));
    }
  }

  Maybe<Variant<Ref<const css::computed::CustomProperty>, GlobalKeyword>>
    ParseCustomPropertyValue(const CSSOMStringAtom &name, const CustomPropertySyntax &syntax,
                             TokenRange tokens, style::BuilderState &state,
                             const ParserContext &context) noexcept
  {
    if (syntax.IsUniversal())
    {
      return css::computed::CustomProperty::CreateForVariableData(name, VariableData::Create(tokens));
    }

    tokens.DiscardWhitespace();
    if (auto keyword = PropertyParser::ParseGlobalKeyword(tokens))
    {
      return *keyword;
    }

    auto components = ParseComponents(syntax, tokens, context);
    auto property = components ? ComputeComponents(name, *components, state) : nullptr;
    if (!property)
    {
      return null;
    }
    Ref<const css::computed::CustomProperty> value = krys::move(property);
    return value;
  }

  RefPtr<const css::computed::CustomProperty>
    ParseCustomPropertyInitialValue(const CSSOMStringAtom &name, const CustomPropertySyntax &syntax,
                                    TokenRange tokens, style::BuilderState &state,
                                    const ParserContext &context) noexcept
  {
    if (syntax.IsUniversal())
    {
      return VariableParser::ParseInitialValueForUniversalSyntax(name, tokens);
    }

    tokens.DiscardWhitespace();
    if (PropertyParser::ParseGlobalKeyword(tokens))
    {
      return nullptr;
    }

    auto components = ParseComponents(syntax, tokens, context);
    return components ? ComputeComponents(name, *components, state) : nullptr;
  }

  ComputedStyleDependencies CollectCustomPropertyValueDependencies(const CustomPropertySyntax &syntax,
                                                                   TokenRange tokens,
                                                                   const ParserContext &context) noexcept
  {
    ComputedStyleDependencies dependencies;
    if (syntax.IsUniversal())
    {
      return dependencies;
    }

    if (auto components = ParseComponents(syntax, tokens, context))
    {
      for (const auto &value : components->Values)
      {
        CollectComputedStyleDependencies(dependencies, value);
      }
    }
    return dependencies;
  }

  bool IsValidCustomPropertyValue(const CustomPropertySyntax &syntax, TokenRange tokens,
                                  const ParserContext &context) noexcept
  {
    return syntax.IsUniversal() || ParseComponents(syntax, tokens, context).has_value();
  }
}
