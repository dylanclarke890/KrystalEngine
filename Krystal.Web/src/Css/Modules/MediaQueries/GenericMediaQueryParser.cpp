/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/MediaQueries/GenericMediaQueryParser.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Css/Internals/KeywordLookup.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/IsImportant.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Parser.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ratio.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/ResolutionDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Ratio.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableParser.hpp"
#include "Krystal.Web/Css/Values/CustomPropertyValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ToLengthConversionData.hpp"

namespace krys::web::css::mq
{
  KRYS_NODISCARD static CSSOMStringAtom ConsumeFeatureName(TokenRange &tokens) noexcept
  {
    if (tokens.Peek().Type() != TokenType::Ident)
    {
      return null;
    }
    auto name = tokens.ConsumeIncludingWhitespace().IdentCodePoints();
    if (IsCustomPropertyName(name))
    {
      return CSSOMStringAtom(name);
    }
    return CSSOMStringAtom(text::ToASCIILower(name));
  }

  Maybe<Feature> FeatureParser::ConsumeFeature(TokenRange &tokens, const ParserContext &context) noexcept
  {
    auto rangeCopy = tokens;
    if (auto feature = ConsumeBooleanOrPlainFeature(tokens, context))
    {
      return feature;
    }

    tokens = rangeCopy;
    return ConsumeRangeFeature(tokens, context);
  }

  KRYS_NODISCARD static RefPtr<Value> ConsumeCustomPropertyValue(const CSSOMStringAtom &propertyName,
                                                                 TokenRange &tokens,
                                                                 const ParserContext &context) noexcept
  {
    auto valueRange = tokens;
    std::ignore = tokens.ConsumeAll();

    // Syntax is that of a valid declaration so !important is allowed. It just gets ignored.
    std::ignore = Parser::ConsumeTrailingImportantAndWhitespace(valueRange);

    if (valueRange.IsAtEnd())
    {
      return CustomPropertyValue::CreateEmpty(propertyName);
    }

    return VariableParser::ParseDeclarationValue(propertyName, valueRange, context);
  }

  Maybe<Feature> FeatureParser::ConsumeBooleanOrPlainFeature(TokenRange &tokens,
                                                             const ParserContext &context) noexcept
  {
    auto consumePlainFeatureName = [&]() -> Pair<CSSOMStringAtom, ComparisonOperator>
    {
      auto name = ConsumeFeatureName(tokens);
      if (name.View().empty())
      {
        return {null, ComparisonOperator::Equal};
      }
      if (IsCustomPropertyName(name.View()))
      {
        return {name, ComparisonOperator::Equal};
      }
      if (name.View().starts_with(u8"min-"))
      {
        return {CSSOMStringAtom(name.View().substr(4)), ComparisonOperator::GreaterThanOrEqual};
      }
      if (name.View().starts_with(u8"max-"))
      {
        return {CSSOMStringAtom(name.View().substr(4)), ComparisonOperator::LessThanOrEqual};
      }

      return {name, ComparisonOperator::Equal};
    };

    auto [featureName, op] = consumePlainFeatureName();
    if (featureName.View().empty())
    {
      return {};
    }

    tokens.DiscardWhitespace();

    if (tokens.IsAtEnd())
    {
      if (op != ComparisonOperator::Equal)
      {
        return {};
      }

      return Feature {featureName, Syntax::Boolean, {}, {}};
    }

    if (tokens.Peek().Type() != TokenType::Colon)
    {
      return {};
    }

    tokens.Discard();
    tokens.DiscardWhitespace();

    auto value = IsCustomPropertyName(featureName.View())
                   ? ConsumeCustomPropertyValue(featureName, tokens, context)
                   : ConsumeValue(tokens, context);

    if (!value)
    {
      return {};
    }

    if (!tokens.IsAtEnd())
    {
      return {};
    }

    return Feature {featureName, Syntax::Plain, {}, Comparison {op, krys::move(value)}};
  }

  Maybe<Feature> FeatureParser::ConsumeRangeFeature(TokenRange &tokens, const ParserContext &context) noexcept
  {
    auto consumeRangeOperator = [&]
    {
      return ConsumeComparisonOperator(tokens);
    };

    bool didFailParsing = false;

    auto consumeLeftComparison = [&]() -> Maybe<Comparison>
    {
      if (tokens.Peek().Type() == TokenType::Ident)
      {
        return {};
      }
      auto value = ConsumeValue(tokens, context);
      if (!value)
      {
        return {};
      }
      auto op = consumeRangeOperator();
      if (!op)
      {
        didFailParsing = true;
        return {};
      }

      return Comparison {*op, krys::move(value)};
    };

    auto consumeRightComparison = [&]() -> Maybe<Comparison>
    {
      auto op = consumeRangeOperator();
      if (!op)
      {
        return {};
      }
      auto value = ConsumeValue(tokens, context);
      if (!value)
      {
        didFailParsing = true;
        return {};
      }

      return Comparison {*op, krys::move(value)};
    };

    auto leftComparison = consumeLeftComparison();

    auto featureName = ConsumeFeatureName(tokens);
    if (featureName.View().empty())
    {
      return {};
    }

    auto rightComparison = consumeRightComparison();

    auto validateComparisons = [&]
    {
      if (didFailParsing)
      {
        return false;
      }
      if (!leftComparison && !rightComparison)
      {
        return false;
      }
      if (!leftComparison || !rightComparison)
      {
        return true;
      }
      // Disallow comparisons like (a=b=c), (a=b<c).
      if (leftComparison->Op == ComparisonOperator::Equal || rightComparison->Op == ComparisonOperator::Equal)
      {
        return false;
      }
      // Disallow comparisons like (a<b>c).
      bool leftIsLess = leftComparison->Op == ComparisonOperator::LessThan
                        || leftComparison->Op == ComparisonOperator::LessThanOrEqual;
      bool rightIsLess = rightComparison->Op == ComparisonOperator::LessThan
                         || rightComparison->Op == ComparisonOperator::LessThanOrEqual;
      return leftIsLess == rightIsLess;
    };

    if (!tokens.IsAtEnd() || !validateComparisons())
    {
      return {};
    }

    return Feature {featureName, Syntax::Range, krys::move(leftComparison), krys::move(rightComparison)};
  }

  Maybe<ComparisonOperator> FeatureParser::ConsumeComparisonOperator(TokenRange &tokens) noexcept
  {
    if (tokens.IsAtEnd())
    {
      return {};
    }
    auto &opToken = tokens.Consume();
    if (tokens.IsAtEnd() || opToken.Type() != TokenType::Delim)
    {
      return {};
    }

    auto isEqualsDelimiter = [&]
    {
      return tokens.Peek().Type() == TokenType::Delim && tokens.Peek().Delimiter() == U'=';
    };

    switch (opToken.Delimiter())
    {
      case U'=': tokens.DiscardWhitespace(); return ComparisonOperator::Equal;
      case U'<':
        if (isEqualsDelimiter())
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return ComparisonOperator::LessThanOrEqual;
        }
        tokens.DiscardWhitespace();
        return ComparisonOperator::LessThan;
      case U'>':
        if (isEqualsDelimiter())
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return ComparisonOperator::GreaterThanOrEqual;
        }
        tokens.DiscardWhitespace();
        return ComparisonOperator::GreaterThan;
      default: return {};
    }
  }

  RefPtr<Value> FeatureParser::ConsumeValue(TokenRange &tokens, const ParserContext &context) noexcept
  {
    using namespace parse_property;

    if (tokens.IsAtEnd())
    {
      return nullptr;
    }

    if (auto value = ConsumeIdent(tokens))
    {
      return value;
    }

    auto state = PropertyParserState {.Context = context};

    if (auto value = ConsumeRatioWithBothNumeratorAndDenominator(tokens, state))
    {
      return value;
    }
    if (auto value = PrimitiveValueResolver<css::specified::Integer<>>::ConsumeAndResolve(tokens, state))
    {
      return value;
    }
    if (auto value = PrimitiveValueResolver<css::specified::Number<>>::ConsumeAndResolve(tokens, state))
    {
      return value;
    }
    // FIXME: Figure out and document why overrideParserMode is explicitly set to HTMLStandardMode here.
    if (auto value = PrimitiveValueResolver<css::specified::Length<>>::ConsumeAndResolve(
          tokens, state, {.OverrideParserMode = ParserMode::HTMLStandard}))
    {
      return value;
    }
    if (auto value = PrimitiveValueResolver<css::specified::Resolution<>>::ConsumeAndResolve(tokens, state))
    {
      return value;
    }

    return nullptr;
  }

  bool FeatureParser::ValidateFeatureAgainstSchema(Feature &feature, const FeatureSchema &schema) noexcept
  {
    auto validateValue = [&](RefPtr<Value> &value)
    {
      auto *primitiveValue = value ? DynamicDowncast<PrimitiveValue>(*value) : nullptr;
      switch (schema.FeatureValueType)
      {
        case FeatureSchema::ValueType::Integer: return primitiveValue && primitiveValue->IsInteger();

        case FeatureSchema::ValueType::Number:  return primitiveValue && primitiveValue->IsNumberOrInteger();

        case FeatureSchema::ValueType::Length:
          if (!primitiveValue)
          {
            return false;
          }
          if (primitiveValue->IsInteger()
              && !primitiveValue->ResolveAsInteger(css::ToLengthConversionData::WithoutElement()))
          {
            return true;
          }
          return primitiveValue->IsLength();

        case FeatureSchema::ValueType::Resolution: return primitiveValue && primitiveValue->IsResolution();

        case FeatureSchema::ValueType::Identifier:
          return primitiveValue && primitiveValue->IsValueId()
                 && std::ranges::contains(schema.ValueIdentifiers, primitiveValue->ValueId());

        case FeatureSchema::ValueType::Ratio:
          if (primitiveValue && primitiveValue->IsNumberOrInteger())
          {
            auto number =
              primitiveValue->ResolveAsNumber<double>(css::ToLengthConversionData::WithoutElement());
            if (number < 0)
            {
              return false;
            }
            value = TypedValue<css::specified::Ratio>::Create(css::specified::Ratio {
              css::specified::Number<NonNegative> {number}, css::specified::Number<NonNegative> {1.0}});
            return true;
          }
          return value && Is<TypedValue<css::specified::Ratio>>(*value);

        case FeatureSchema::ValueType::CustomProperty: return value && Is<CustomPropertyValue>(*value);
      }
      krys_debug_assert_msg(false, "Unknown feature value type");
      return false;
    };

    auto isValid = [&]
    {
      if (schema.FeatureType == FeatureSchema::Type::Discrete)
      {
        if (feature.Syntax == Syntax::Range)
        {
          return false;
        }
        if (feature.RightComparison && feature.RightComparison->Op != ComparisonOperator::Equal)
        {
          return false;
        }
      }
      if (schema.FeatureValueType == FeatureSchema::ValueType::CustomProperty)
      {
        if (!IsCustomPropertyName(feature.Name.View()))
        {
          return false;
        }
      }
      if (feature.LeftComparison)
      {
        if (!validateValue(feature.LeftComparison->Value))
        {
          return false;
        }
      }
      if (feature.RightComparison)
      {
        if (!validateValue(feature.RightComparison->Value))
        {
          return false;
        }
      }
      return true;
    }();

    feature.Schema = isValid ? &schema : nullptr;
    return isValid;
  }
}
