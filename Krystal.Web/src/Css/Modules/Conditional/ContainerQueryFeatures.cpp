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

#include "Krystal.Web/Css/Modules/Conditional/ContainerQueryFeatures.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/Builder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/MatchResult.hpp"
#include "Krystal.Web/Css/Modules/MediaQueries/GenericMediaQueryEvaluator.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/FrequencyDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/ResolutionDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TimeDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/Css/Values/CustomPropertyValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

namespace krys::web::css::cq
{
  enum class UsesSVGZoomRulesForLength : bool
  {
    No,
    Yes,
  };

  namespace
  {
    KRYS_NODISCARD LayoutUnit UnscaledSizeForPrincipleBox(const css::computed::PreferredSize &computedSize,
                                                          LayoutUnit usedSize,
                                                          UsesSVGZoomRulesForLength usesSVGZoomRulesForLength,
                                                          float usedZoom) noexcept
    {
      if (usesSVGZoomRulesForLength == UsesSVGZoomRulesForLength::Yes || !computedSize.IsFixed())
      {
        return usedSize;
      }
      return LayoutUnit {usedSize / usedZoom};
    }

    KRYS_NODISCARD UsesSVGZoomRulesForLength UsesSVGZoomRules(const RenderStyle &style) noexcept
    {
      return style.UseSVGZoomRulesForLength() ? UsesSVGZoomRulesForLength::Yes
                                              : UsesSVGZoomRulesForLength::No;
    }
  }

  struct SizeFeatureSchema : public mq::FeatureSchema
  {
    SizeFeatureSchema(const CSSOMStringAtom &name, Type type, ValueType valueType,
                      EnumSet<mq::MediaQueryDynamicDependency> dependencies,
                      FixedList<ValueId> &&valueIdentifiers = {}) noexcept
        : mq::FeatureSchema(name, type, valueType, dependencies, krys::move(valueIdentifiers))
    {
    }

    KRYS_NODISCARD mq::EvaluationResult
      Evaluate(const mq::Feature &feature,
               const mq::FeatureEvaluationContext &context) const noexcept override
    {
      // "If the query container does not have a principal box, or the principal box is not a layout
      // containment box, or the query container does not support container size queries on the relevant axes,
      // then the result of evaluating the size feature is unknown."
      // https://drafts.csswg.org/css-contain-3/#size-container
      auto *renderer = DynamicDowncast<RenderBox>(context.Renderer.get());
      if (!renderer)
      {
        return mq::EvaluationResult::Unknown;
      }

      if (!renderer->HasEligibleContainmentForSizeQuery())
      {
        return mq::EvaluationResult::Unknown;
      }

      return Evaluate(feature, *renderer, context.ConversionData);
    }

    KRYS_NODISCARD virtual mq::EvaluationResult Evaluate(const mq::Feature &, const RenderBox &,
                                                         const ToLengthConversionData &) const noexcept = 0;
  };

  namespace features
  {
    using Dependency = mq::MediaQueryDynamicDependency;

    struct WidthFeatureSchema : public SizeFeatureSchema
    {
      WidthFeatureSchema() noexcept
          : SizeFeatureSchema(u8"width", mq::FeatureSchema::Type::Range, mq::FeatureSchema::ValueType::Length,
                              Dependency::Viewport)
      {
      }

      // SizeFeatureSchema conformance

      using SizeFeatureSchema::Evaluate;

      KRYS_NODISCARD mq::EvaluationResult
        Evaluate(const mq::Feature &feature, const RenderBox &renderer,
                 const ToLengthConversionData &conversionData) const noexcept override
      {
        const auto &renderStyle = renderer.Style();
        auto width = UnscaledSizeForPrincipleBox(renderStyle.Width(), renderer.ContentBoxWidth(),
                                                 UsesSVGZoomRules(renderStyle), renderStyle.UsedZoom());
        return mq::EvaluateLengthFeature(feature, width, conversionData);
      }
    };

    struct HeightFeatureSchema : public SizeFeatureSchema
    {
      HeightFeatureSchema() noexcept
          : SizeFeatureSchema(u8"height", mq::FeatureSchema::Type::Range,
                              mq::FeatureSchema::ValueType::Length, Dependency::Viewport)
      {
      }

      // SizeFeatureSchema conformance

      using SizeFeatureSchema::Evaluate;

      KRYS_NODISCARD mq::EvaluationResult
        Evaluate(const mq::Feature &feature, const RenderBox &renderer,
                 const ToLengthConversionData &conversionData) const noexcept override
      {
        const auto &renderStyle = renderer.Style();
        auto height = UnscaledSizeForPrincipleBox(renderStyle.Height(), renderer.ContentBoxHeight(),
                                                  UsesSVGZoomRules(renderStyle), renderStyle.UsedZoom());
        return mq::EvaluateLengthFeature(feature, height, conversionData);
      }
    };

    struct InlineSizeFeatureSchema : public SizeFeatureSchema
    {
      InlineSizeFeatureSchema() noexcept
          : SizeFeatureSchema(u8"inline-size", mq::FeatureSchema::Type::Range,
                              mq::FeatureSchema::ValueType::Length, Dependency::Viewport)
      {
      }

      // SizeFeatureSchema conformance

      using SizeFeatureSchema::Evaluate;

      KRYS_NODISCARD mq::EvaluationResult
        Evaluate(const mq::Feature &feature, const RenderBox &renderer,
                 const ToLengthConversionData &conversionData) const noexcept override
      {
        const auto &renderStyle = renderer.Style();
        auto logicalWidth =
          UnscaledSizeForPrincipleBox(renderStyle.LogicalWidth(), renderer.ContentBoxLogicalWidth(),
                                      UsesSVGZoomRules(renderStyle), renderStyle.UsedZoom());
        return mq::EvaluateLengthFeature(feature, logicalWidth, conversionData);
      }
    };

    struct BlockSizeFeatureSchema : public SizeFeatureSchema
    {
      BlockSizeFeatureSchema() noexcept
          : SizeFeatureSchema(u8"block-size", mq::FeatureSchema::Type::Range,
                              mq::FeatureSchema::ValueType::Length, Dependency::Viewport)
      {
      }

      // SizeFeatureSchema conformance

      using SizeFeatureSchema::Evaluate;

      KRYS_NODISCARD mq::EvaluationResult
        Evaluate(const mq::Feature &feature, const RenderBox &renderer,
                 const ToLengthConversionData &conversionData) const noexcept override
      {
        const auto &renderStyle = renderer.Style();
        auto logicalHeight =
          UnscaledSizeForPrincipleBox(renderStyle.LogicalHeight(), renderer.ContentBoxLogicalHeight(),
                                      UsesSVGZoomRules(renderStyle), renderStyle.UsedZoom());
        return mq::EvaluateLengthFeature(feature, logicalHeight, conversionData);
      }
    };

    struct AspectRatioFeatureSchema : public SizeFeatureSchema
    {
      AspectRatioFeatureSchema() noexcept
          : SizeFeatureSchema(u8"aspect-ratio", mq::FeatureSchema::Type::Range,
                              mq::FeatureSchema::ValueType::Ratio, Dependency::Viewport)
      {
      }

      // SizeFeatureSchema conformance

      using SizeFeatureSchema::Evaluate;

      KRYS_NODISCARD mq::EvaluationResult
        Evaluate(const mq::Feature &feature, const RenderBox &renderer,
                 const ToLengthConversionData &conversionData) const noexcept override
      {
        return mq::EvaluateRatioFeature(feature, SizeF(renderer.ContentBoxSize()), conversionData);
      }
    };

    struct OrientationFeatureSchema : public SizeFeatureSchema
    {
      OrientationFeatureSchema() noexcept
          : SizeFeatureSchema(u8"orientation", mq::FeatureSchema::Type::Discrete,
                              mq::FeatureSchema::ValueType::Identifier, Dependency::Viewport,
                              FixedList {ValueId::Portrait, ValueId::Landscape})
      {
      }

      // SizeFeatureSchema conformance

      using SizeFeatureSchema::Evaluate;

      KRYS_NODISCARD mq::EvaluationResult
        Evaluate(const mq::Feature &feature, const RenderBox &renderer,
                 const ToLengthConversionData &conversionData) const noexcept override
      {
        bool isPortrait = renderer.ContentBoxHeight() >= renderer.ContentBoxWidth();
        return mq::EvaluateIdentifierFeature(feature, isPortrait ? ValueId::Portrait : ValueId::Landscape,
                                             conversionData);
      }
    };

    struct StyleFeatureSchema : public mq::FeatureSchema
    {
      StyleFeatureSchema() noexcept
          : mq::FeatureSchema(u8"style", mq::FeatureSchema::Type::Discrete,
                              mq::FeatureSchema::ValueType::CustomProperty, {})
      {
      }

      // mq::FeatureSchema conformance

      KRYS_NODISCARD mq::EvaluationResult
        Evaluate(const mq::Feature &feature,
                 const mq::FeatureEvaluationContext &context) const noexcept override
      {
        if (!context.ConversionData.Style() || !context.ConversionData.ParentStyle())
        {
          return mq::EvaluationResult::False;
        }

        auto &style = *context.ConversionData.Style();

        auto *customPropertyValue = style.CustomPropertyValue(feature.Name);
        if (!feature.RightComparison)
        {
          return mq::ToEvaluationResult(customPropertyValue && !customPropertyValue->IsGuaranteedInvalid());
        }

        auto *featureValue = DynamicDowncast<CustomPropertyValue>(feature.RightComparison->Value.get());
        krys_debug_assert(featureValue);
        auto resolvedFeatureValue = ResolveQueriedValue(*featureValue, context);

        if (!resolvedFeatureValue)
        {
          return mq::EvaluationResult::False;
        }

        // Guaranteed-invalid values match guaranteed-invalid values.
        if (resolvedFeatureValue->IsGuaranteedInvalid())
        {
          return mq::ToEvaluationResult(!customPropertyValue || customPropertyValue->IsGuaranteedInvalid());
        }

        krys_debug_assert(feature.RightComparison->Op == mq::ComparisonOperator::Equal);
        return mq::ToEvaluationResult(customPropertyValue && *customPropertyValue == *resolvedFeatureValue);
      }

      // https://drafts.csswg.org/css-conditional-5/#evaluate-a-style-range
      KRYS_NODISCARD mq::EvaluationResult
        EvaluateStyleRange(const mq::StyleRange &range,
                           const mq::FeatureEvaluationContext &context) const noexcept override
      {
        if (!context.ConversionData.Style() || !context.ConversionData.ParentStyle())
        {
          return mq::EvaluationResult::False;
        }

        List<RefPtr<PrimitiveValue>> values;
        for (auto &rangeValue : range.Values)
        {
          // A custom property name is substituted as if it were var(), and other values have their
          // substitution functions replaced.
          auto substituted = [&]() -> RefPtr<const style::CustomProperty>
          {
            if (!rangeValue.Value)
            {
              return ShareRefPtr(
                context.ConversionData.Style()->CustomPropertyValue(rangeValue.CustomPropertyName));
            }
            return ResolveQueriedValue(Downcast<CustomPropertyValue>(*rangeValue.Value), context);
          }();
          if (!substituted || substituted->IsGuaranteedInvalid())
          {
            return mq::EvaluationResult::False;
          }

          // Then each must parse as a <number>, <percentage>, <length>, <angle>, <time>, <frequency> or
          // <resolution>.
          TokenRange tokens {Span<const Token>(substituted->Tokens())};
          tokens.DiscardWhitespace();
          auto state = PropertyParserState {.Context = StrictParserContext()};
          auto value = PrimitiveValueResolver<css::specified::Number<>, css::specified::Percentage<>,
                                              css::specified::Length<>, css::specified::Angle<>,
                                              css::specified::Time<>, css::specified::Frequency<>,
                                              css::specified::Resolution<>>::ConsumeAndResolve(tokens, state);
          tokens.DiscardWhitespace();
          if (!value || !tokens.IsAtEnd())
          {
            return mq::EvaluationResult::False;
          }
          values.push_back(krys::move(value));
        }

        auto category = [](const PrimitiveValue &value)
        {
          if (value.IsNumberOrInteger())
          {
            return Category::Number;
          }
          // A calc() mixing a percentage with a length has no unit, and compares with nothing.
          return CategoryForUnitType(value.Unit()).value_or(Category::LengthPercentage);
        };

        // A unitless zero is a zero length when compared against lengths.
        bool hasLength = std::ranges::any_of(values, [](auto &value) { return value->IsLength(); });

        Maybe<Category> commonCategory;
        List<double> numbers;
        auto &conversionData = context.ConversionData;
        for (auto &value : values)
        {
          auto valueCategory = category(*value);
          if (hasLength && valueCategory == Category::Number && !value->ResolveAsNumber(conversionData))
          {
            numbers.push_back(0.0);
            valueCategory = Category::Length;
          }
          else
          {
            switch (valueCategory)
            {
              case Category::Number:     numbers.push_back(value->ResolveAsNumber(conversionData)); break;
              case Category::Percentage: numbers.push_back(value->ResolveAsPercentage(conversionData)); break;
              case Category::Angle:      numbers.push_back(value->ResolveAsAngle(conversionData)); break;
              case Category::Time:       numbers.push_back(value->ResolveAsTime(conversionData)); break;
              case Category::Resolution: numbers.push_back(value->ResolveAsResolution(conversionData)); break;
              case Category::Frequency:
                numbers.push_back(
                  ConvertUnit(value->Resolve<double>(conversionData), value->Unit(), UnitType::hz)
                    .value_or(0));
                break;
              default:
                if (!value->IsLength())
                {
                  return mq::EvaluationResult::False;
                }
                numbers.push_back(value->ResolveAsLength<double>(conversionData));
                valueCategory = Category::Length;
                break;
            }
          }

          if (commonCategory && *commonCategory != valueCategory)
          {
            return mq::EvaluationResult::False;
          }
          commonCategory = valueCategory;
        }

        for (auto i = 0uz; i < range.Operators.size(); ++i)
        {
          if (!Compare(range.Operators[i], numbers[i], numbers[i + 1uz]))
          {
            return mq::EvaluationResult::False;
          }
        }
        return mq::EvaluationResult::True;
      }

    private:
      KRYS_NODISCARD static bool Compare(mq::ComparisonOperator op, double left, double right) noexcept
      {
        switch (op)
        {
          case mq::ComparisonOperator::LessThan:           return left < right;
          case mq::ComparisonOperator::LessThanOrEqual:    return left <= right;
          case mq::ComparisonOperator::Equal:              return left == right;
          case mq::ComparisonOperator::GreaterThan:        return left > right;
          case mq::ComparisonOperator::GreaterThanOrEqual: return left >= right;
        }
        krys_unreachable();
      }

      /// @brief Resolves a queried value for var() references, CSS-wide keywords and registered properties.
      KRYS_NODISCARD static RefPtr<const style::CustomProperty>
        ResolveQueriedValue(const CustomPropertyValue &value,
                            const mq::FeatureEvaluationContext &context) noexcept
      {
        auto builderContext =
          style::BuilderContext {ShareRefPtr(context.Document.get()), context.ConversionData.ParentStyle(),
                                 context.ConversionData.RootStyle(),
                                 ShareRefPtr(context.ConversionData.ElementForContainerUnitResolution())};

        auto dummyStyle = RenderStyle::Clone(*context.ConversionData.Style());
        auto dummyMatchResult = style::MatchResult::Create();

        auto styleBuilder = style::Builder {dummyStyle, krys::move(builderContext), *dummyMatchResult};
        return styleBuilder.ResolveCustomPropertyForContainerQueries(value);
      }
    };

    // MARK: - Singleton readonly instances of FeatureSchemas

    const mq::FeatureSchema &Width() noexcept
    {
      static MainThreadNeverDestroyed<WidthFeatureSchema> schema;
      return schema;
    }

    const mq::FeatureSchema &Height() noexcept
    {
      static MainThreadNeverDestroyed<HeightFeatureSchema> schema;
      return schema;
    }

    const mq::FeatureSchema &InlineSize() noexcept
    {
      static MainThreadNeverDestroyed<InlineSizeFeatureSchema> schema;
      return schema;
    }

    const mq::FeatureSchema &BlockSize() noexcept
    {
      static MainThreadNeverDestroyed<BlockSizeFeatureSchema> schema;
      return schema;
    }

    const mq::FeatureSchema &AspectRatio() noexcept
    {
      static MainThreadNeverDestroyed<AspectRatioFeatureSchema> schema;
      return schema;
    }

    const mq::FeatureSchema &Orientation() noexcept
    {
      static MainThreadNeverDestroyed<OrientationFeatureSchema> schema;
      return schema;
    }

    const mq::FeatureSchema &Style() noexcept
    {
      static MainThreadNeverDestroyed<StyleFeatureSchema> schema;
      return schema;
    }

    List<const mq::FeatureSchema *> AllSchemas() noexcept
    {
      return {
        &Width(), &Height(), &InlineSize(), &BlockSize(), &AspectRatio(), &Orientation(),
      };
    }
  }
}
