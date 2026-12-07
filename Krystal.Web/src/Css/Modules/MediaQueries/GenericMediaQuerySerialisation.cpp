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

#include "Krystal.Web/Css/Modules/MediaQueries/GenericMediaQuerySerialisation.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"

namespace krys::web::css::mq
{
  static void Serialise(StringBuilder &builder, const QueryInParens &queryInParens) noexcept
  {
    krys::SwitchOn(
      queryInParens,
      [&](const auto &node)
      {
        if (node.FunctionId)
        {
          builder.Append(ToString(*node.FunctionId));
        }
        builder.Append(u8'(');
        Serialise(builder, node);
        builder.Append(u8')');
      },
      [&](const GeneralEnclosed &generalEnclosed)
      {
        builder.Append(generalEnclosed.Name);
        builder.Append(u8'(');
        builder.Append(generalEnclosed.Text);
        builder.Append(u8')');
      });
  }

  void Serialise(StringBuilder &builder, const Condition &condition) noexcept
  {
    if (condition.Queries.size() == 1 && condition.LogicalOperator == LogicalOperator::Not)
    {
      builder.Append(u8"not ");
      Serialise(builder, condition.Queries.front());
      return;
    }

    for (auto &query : condition.Queries)
    {
      if (&query != &condition.Queries.front())
      {
        builder.Append(condition.LogicalOperator == LogicalOperator::And ? u8" and " : u8" or ");
      }
      Serialise(builder, query);
    }
  }

  static void SerialiseRangeComparisonOperator(StringBuilder &builder, ComparisonOperator op) noexcept
  {
    builder.Append(u8' ');
    switch (op)
    {
      case ComparisonOperator::LessThan:           builder.Append(u8'<'); break;
      case ComparisonOperator::LessThanOrEqual:    builder.Append(u8"<="); break;
      case ComparisonOperator::Equal:              builder.Append(u8'='); break;
      case ComparisonOperator::GreaterThan:        builder.Append(u8'>'); break;
      case ComparisonOperator::GreaterThanOrEqual: builder.Append(u8">="); break;
    }
    builder.Append(u8' ');
  }

  void Serialise(StringBuilder &builder, const StyleRange &range) noexcept
  {
    for (auto i = 0uz; i < range.Values.size(); ++i)
    {
      if (i)
      {
        SerialiseRangeComparisonOperator(builder, range.Operators[i - 1uz]);
      }
      auto &value = range.Values[i];
      if (value.Value)
      {
        builder.Append(value.Value->CssText(DefaultSerialisationContext()));
      }
      else
      {
        SerialiseIdentifier(value.CustomPropertyName.ToString(), builder);
      }
    }
  }

  static void SerialiseFeatureValue(StringBuilder &builder, const FeatureValue &value) noexcept
  {
    const auto &context = DefaultSerialisationContext();
    krys::SwitchOn(
      value, [&](ValueId keyword) { builder.Append(ToString(keyword)); },
      [&](const Ref<CustomPropertyValue> &customValue) { builder.Append(customValue->CssText(context)); },
      [&](const auto &other) { css::Serialise(builder, context, other); });
  }

  void Serialise(StringBuilder &builder, const Feature &feature) noexcept
  {
    auto serialiseRangeComparisonOperator = [&](ComparisonOperator op)
    {
      SerialiseRangeComparisonOperator(builder, op);
    };

    CSSOMString name {feature.Name.View()};

    switch (feature.Syntax)
    {
      case Syntax::Boolean: SerialiseIdentifier(name, builder); break;

      case Syntax::Plain:
        switch (feature.RightComparison->Op)
        {
          case ComparisonOperator::LessThanOrEqual:    builder.Append(u8"max-"); break;
          case ComparisonOperator::Equal:              break;
          case ComparisonOperator::GreaterThanOrEqual: builder.Append(u8"min-"); break;
          case ComparisonOperator::LessThan:
          case ComparisonOperator::GreaterThan:
            krys_debug_assert_msg(false, "Plain features only use <=, = and >=");
            break;
        }
        SerialiseIdentifier(name, builder);

        builder.Append(u8": ");
        SerialiseFeatureValue(builder, feature.RightComparison->Value);
        break;

      case Syntax::Range:
        if (feature.LeftComparison)
        {
          SerialiseFeatureValue(builder, feature.LeftComparison->Value);
          serialiseRangeComparisonOperator(feature.LeftComparison->Op);
        }

        SerialiseIdentifier(name, builder);

        if (feature.RightComparison)
        {
          serialiseRangeComparisonOperator(feature.RightComparison->Op);
          SerialiseFeatureValue(builder, feature.RightComparison->Value);
        }
        break;
    }
  }
}
