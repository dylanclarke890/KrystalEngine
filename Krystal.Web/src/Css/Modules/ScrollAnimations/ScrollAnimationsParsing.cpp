/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/SingleScrollTimelineName.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ScrollValue.hpp"
#include "Krystal.Web/Css/Values/ViewValue.hpp"

namespace krys::web::css::parse_property
{
  bool IsAnimationRangeKeyword(ValueId id) noexcept
  {
    return IdentMatches<ValueId::Normal, ValueId::Cover, ValueId::Contain, ValueId::Entry, ValueId::Exit,
                        ValueId::EntryCrossing, ValueId::ExitCrossing>(id);
  }

  RefPtr<Value> ConsumeAnimationTimelineScroll(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <scroll()> = scroll( [ <scroller> || <axis> ]? )
    // <scroller> = root | nearest | self
    // <axis> = block | inline | x | y
    // https://drafts.csswg.org/scroll-animations-1/#scroll-notation

    if (tokens.Peek().Type() != TokenType::Function || tokens.Peek().FunctionId() != ValueId::Scroll)
    {
      return nullptr;
    }

    auto args = ConsumeFunction(tokens);

    if (args.IsAtEnd())
    {
      return ScrollValue::Create(nullptr, nullptr);
    }

    auto scroller = PropertyParsing::ConsumeScroller(args);
    auto axis = PropertyParsing::ConsumeAxis(args);

    // Try <scroller> again since the order of <scroller> and <axis> is not guaranteed.
    if (!scroller)
    {
      scroller = PropertyParsing::ConsumeScroller(args);
    }

    // If there are values left to consume, these are not valid <scroller> or <axis> and the function is
    // invalid.
    if (!args.IsAtEnd())
    {
      return nullptr;
    }

    return ScrollValue::Create(krys::move(scroller), krys::move(axis));
  }

  RefPtr<Value> ConsumeAnimationTimelineView(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <view()> = view( [ <axis> || <'view-timeline-inset'> ]? )
    // <axis> = block | inline | x | y
    // <'view-timeline-inset'> = [ [ auto | <length-percentage> ]{1,2} ]#
    // https://drafts.csswg.org/scroll-animations-1/#view-notation

    if (tokens.Peek().Type() != TokenType::Function || tokens.Peek().FunctionId() != ValueId::View)
    {
      return nullptr;
    }

    auto args = ConsumeFunction(tokens);

    if (args.IsAtEnd())
    {
      return ViewValue::Create();
    }

    auto axis = PropertyParsing::ConsumeAxis(args);
    auto startInset = PropertyParsing::ConsumeSingleViewTimelineInset(args, state);
    auto endInset = PropertyParsing::ConsumeSingleViewTimelineInset(args, state);

    // Try <axis> again since the order of <axis> and <'view-timeline-inset'> is not guaranteed.
    if (!axis)
    {
      axis = PropertyParsing::ConsumeAxis(args);
    }

    // If there are values left to consume, these are not valid <axis> or <'view-timeline-inset'> and the
    // function is invalid.
    if (!args.IsAtEnd())
    {
      return nullptr;
    }

    return ViewValue::Create(krys::move(axis), krys::move(startInset), krys::move(endInset));
  }

  RefPtr<Value> ConsumeSingleViewTimelineInsetItem(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <single-view-timeline-inset-item-item> = <single-view-timeline-inset>{1,2}
    // https://drafts.csswg.org/scroll-animations-1/#propdef-view-timeline-inset

    using Consumer = MetaConsumer<keywords::Auto, css::specified::LengthPercentage<>>;
    auto start = Consumer::Consume(tokens, state);
    if (!start)
    {
      return nullptr;
    }

    css::specified::ViewTimelineInsetItem item {.Start = krys::move(*start)};
    if (auto end = Consumer::Consume(tokens, state); end && *end != item.Start)
    {
      item.End = krys::move(*end);
    }
    return TypedValue<css::specified::ViewTimelineInsetItem>::Create(krys::move(item));
  }

  RefPtr<Value> ParseSingleViewTimelineInsetItem(const CSSOMString &input,
                                                 const ParserContext &context) noexcept
  {
    auto inputStream = InputStream(input);
    auto tokenizer = Tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto tokens = tokenizer.Tokens();

    // Handle leading whitespace.
    tokens.DiscardWhitespace();

    auto state = PropertyParserState {.Context = context};
    auto result = ConsumeSingleViewTimelineInsetItem(tokens, state);

    // Handle trailing whitespace.
    tokens.DiscardWhitespace();

    if (!tokens.IsAtEnd())
    {
      return {};
    }

    return result;
  }

  RefPtr<Value> ConsumeSingleAnimationRange(TokenRange &tokens, PropertyParserState &state,
                                            css::computed::SingleAnimationRangeType type) noexcept
  {
    // <'animation-range-{start|end}'> = normal | <length-percentage> | <timeline-range-name>
    // <length-percentage>? https://drafts.csswg.org/scroll-animations-1/#propdef-animation-range-start

    using css::specified::SingleAnimationRange;
    using LengthPercentage = css::specified::LengthPercentage<>;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return TypedValue<SingleAnimationRange>::Create(SingleAnimationRange {keywords::Normal {}});
    }

    if (auto name = MetaConsumer<keywords::Cover, keywords::Contain, keywords::Entry, keywords::Exit,
                                 keywords::EntryCrossing, keywords::ExitCrossing>::Consume(tokens, state))
    {
      css::specified::NamedAnimationRange named {.Name = krys::move(*name)};
      if (auto offset = MetaConsumer<LengthPercentage>::Consume(tokens, state))
      {
        // The edge's default offset is left out.
        auto defaultOffset = type == css::computed::SingleAnimationRangeType::Start
                               ? LengthPercentage {0_css_percentage}
                               : LengthPercentage {100_css_percentage};
        if (*offset != defaultOffset)
        {
          named.Offset = krys::move(*offset);
        }
      }
      return TypedValue<SingleAnimationRange>::Create(SingleAnimationRange {krys::move(named)});
    }

    if (auto offset = MetaConsumer<LengthPercentage>::Consume(tokens, state))
    {
      return TypedValue<SingleAnimationRange>::Create(SingleAnimationRange {krys::move(*offset)});
    }
    return nullptr;
  }

  RefPtr<Value> ConsumeSingleAnimationRangeStart(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeSingleAnimationRange(tokens, state, css::computed::SingleAnimationRangeType::Start);
  }

  RefPtr<Value> ConsumeSingleAnimationRangeEnd(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeSingleAnimationRange(tokens, state, css::computed::SingleAnimationRangeType::End);
  }

  RefPtr<Value> ParseSingleAnimationRange(const CSSOMString &input, const ParserContext &context,
                                          css::computed::SingleAnimationRangeType type) noexcept
  {
    auto inputStream = InputStream(input);
    auto tokenizer = Tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto tokens = tokenizer.Tokens();

    // Handle leading whitespace.
    tokens.DiscardWhitespace();

    auto state = PropertyParserState {.Context = context};
    auto result = ConsumeSingleAnimationRange(tokens, state, type);

    // Handle trailing whitespace.
    tokens.DiscardWhitespace();

    if (!tokens.IsAtEnd())
    {
      return {};
    }

    return result;
  }

  bool ConsumeScrollTimelineShorthand(TokenRange &tokens, PropertyParserState &state,
                                      const PropertyShorthand &, PropertyParserResult &result) noexcept
  {
    ValueListBuilder namesList;
    ValueListBuilder axesList;

    do
    {
      // A valid scroll-timeline-name is required.
      if (auto name = ConsumeSingleScrollTimelineName(tokens, state))
      {
        namesList.push_back(krys::move(name));
      }
      else
      {
        return false;
      }

      // A scroll-timeline-axis is optional.
      if (tokens.Peek().Type() == TokenType::Comma || tokens.IsAtEnd())
      {
        axesList.push_back(PrimitiveValue::Create(ValueId::Block));
      }
      else if (auto axis = PropertyParsing::ConsumeAxis(tokens))
      {
        axesList.push_back(krys::move(axis));
      }
      else
      {
        return false;
      }
    } while (ConsumeComma(tokens));

    if (namesList.empty())
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::ScrollTimelineName,
                                          ValueList::CreateCommaSeparated(krys::move(namesList)));
    if (!axesList.empty())
    {
      result.AddPropertyForCurrentShorthand(state, PropertyId::ScrollTimelineAxis,
                                            ValueList::CreateCommaSeparated(krys::move(axesList)));
    }

    return true;
  }

  bool ConsumeViewTimelineShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                    PropertyParserResult &result) noexcept
  {
    ValueListBuilder namesList;
    ValueListBuilder axesList;
    ValueListBuilder insetsList;

    auto DefaultAxis = [] -> Ref<Value>
    {
      return PrimitiveValue::Create(ValueId::Block);
    };

    auto DefaultInsets = [] -> Ref<Value>
    {
      return PrimitiveValue::Create(ValueId::Auto);
    };

    do
    {
      // A valid view-timeline-name is required.
      if (auto name = ConsumeSingleScrollTimelineName(tokens, state))
      {
        namesList.push_back(krys::move(name));
      }
      else
      {
        return false;
      }

      // Both a view-timeline-axis and a view-timeline-inset are optional.
      if (tokens.Peek().Type() != TokenType::Comma && !tokens.IsAtEnd())
      {
        RefPtr axis = PropertyParsing::ConsumeAxis(tokens);
        RefPtr insets = ConsumeSingleViewTimelineInsetItem(tokens, state);

        // Since the order of view-timeline-axis and view-timeline-inset is not guaranteed, let's try
        // view-timeline-axis again.
        if (!axis)
        {
          axis = PropertyParsing::ConsumeAxis(tokens);
        }

        if (!axis && !insets)
        {
          return false;
        }

        if (axis)
        {
          axesList.push_back(krys::move(axis));
        }
        else
        {
          axesList.push_back(DefaultAxis());
        }

        if (insets)
        {
          insetsList.push_back(krys::move(insets));
        }
        else
        {
          insetsList.push_back(DefaultInsets());
        }
      }
      else
      {
        axesList.push_back(DefaultAxis());
        insetsList.push_back(DefaultInsets());
      }
    } while (ConsumeComma(tokens));

    if (namesList.empty())
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::ViewTimelineName,
                                          ValueList::CreateCommaSeparated(krys::move(namesList)));
    result.AddPropertyForCurrentShorthand(state, PropertyId::ViewTimelineAxis,
                                          ValueList::CreateCommaSeparated(krys::move(axesList)));
    result.AddPropertyForCurrentShorthand(state, PropertyId::ViewTimelineInset,
                                          ValueList::CreateCommaSeparated(krys::move(insetsList)));

    return true;
  }

  bool ConsumeAnimationRangeShorthand(TokenRange &tokens, PropertyParserState &state,
                                      const PropertyShorthand &, PropertyParserResult &result) noexcept
  {
    ValueListBuilder startList;
    ValueListBuilder endList;

    do
    {
      RefPtr<Value> start = ConsumeSingleAnimationRangeStart(tokens, state);
      if (!start)
      {
        return false;
      }
      tokens.DiscardWhitespace();

      RefPtr<Value> end;
      if (tokens.IsAtEnd() || tokens.Peek().Type() == TokenType::Comma)
      {
        // From the spec: If <'animation-range-end'> is omitted and <'animation-range-start'> includes a
        // component, then animation-range-end is set to that same and 100%. Otherwise, any omitted longhand
        // is set to its initial value.
        using css::specified::SingleAnimationRange;
        const auto &startRange = Downcast<TypedValue<SingleAnimationRange>>(*start).Get();
        if (const auto *named = std::get_if<css::specified::NamedAnimationRange>(&startRange.Value))
        {
          end = TypedValue<SingleAnimationRange>::Create(
            SingleAnimationRange {css::specified::NamedAnimationRange {.Name = named->Name}});
        }
        else
        {
          end = TypedValue<SingleAnimationRange>::Create(SingleAnimationRange {keywords::Normal {}});
        }
      }
      else
      {
        end = ConsumeSingleAnimationRangeEnd(tokens, state);
        tokens.DiscardWhitespace();
        if (!end)
        {
          return false;
        }
      }

      startList.push_back(krys::move(start));
      endList.push_back(krys::move(end));
    } while (ConsumeComma(tokens));

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::AnimationRangeStart,
                                          ValueList::CreateCommaSeparated(krys::move(startList)));
    result.AddPropertyForCurrentShorthand(state, PropertyId::AnimationRangeEnd,
                                          ValueList::CreateCommaSeparated(krys::move(endList)));

    return true;
  }

  RefPtr<Value> ConsumeSingleScrollTimelineName(TokenRange &tokens, PropertyParserState &) noexcept
  {
    using css::specified::SingleScrollTimelineName;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<SingleScrollTimelineName>::Create(SingleScrollTimelineName {keywords::None {}});
    }
    if (auto name = ConsumeDashedIdentRaw(tokens))
    {
      return TypedValue<SingleScrollTimelineName>::Create(
        SingleScrollTimelineName {CustomIdentifier {CSSOMStringAtom {*name}}});
    }
    return nullptr;
  }
}
