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

#include "Krystal.Web/Css/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRangeEnd.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRangeStart.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleScrollTimelineName.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::parse_property
{
  bool IsAnimationRangeKeyword(ValueId id) noexcept
  {
    return IdentMatches<ValueId::Normal, ValueId::Cover, ValueId::Contain, ValueId::Entry, ValueId::Exit,
                        ValueId::EntryCrossing, ValueId::ExitCrossing>(id);
  }

  namespace
  {
    KRYS_NODISCARD css::specified::ScrollTimelineAxis DefaultTimelineAxis() noexcept
    {
      return keywords::Block {};
    }
  }

  Maybe<css::specified::ViewTimelineInsetItem>
    ParseSingleViewTimelineInsetItem(const CSSOMString &input, const ParserContext &context) noexcept
  {
    auto inputStream = InputStream(input);
    auto tokenizer = Tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto tokens = tokenizer.Tokens();

    // Handle leading whitespace.
    tokens.DiscardWhitespace();

    auto state = PropertyParserState {.Context = context};
    auto result = Parse<css::specified::ViewTimelineInsetItem>(tokens, state);

    // Handle trailing whitespace.
    tokens.DiscardWhitespace();

    if (!tokens.IsAtEnd())
    {
      return {};
    }

    return result;
  }

  Maybe<css::specified::SingleAnimationRange>
    ParseSingleAnimationRange(const CSSOMString &input, const ParserContext &context,
                              css::computed::SingleAnimationRangeType type) noexcept
  {
    auto inputStream = InputStream(input);
    auto tokenizer = Tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto tokens = tokenizer.Tokens();

    // Handle leading whitespace.
    tokens.DiscardWhitespace();

    auto state = PropertyParserState {.Context = context};
    Maybe<css::specified::SingleAnimationRange> result;
    if (type == css::computed::SingleAnimationRangeType::Start)
    {
      result = Parse<css::specified::SingleAnimationRangeStart>(tokens, state);
    }
    else
    {
      result = Parse<css::specified::SingleAnimationRangeEnd>(tokens, state);
    }

    // Handle trailing whitespace.
    tokens.DiscardWhitespace();

    if (!tokens.IsAtEnd())
    {
      return {};
    }

    return result;
  }

  bool ConsumeScrollTimelineShorthand(TokenRange &tokens, PropertyParserState &state,
                                      const PropertyShorthand &, ShorthandResult &result) noexcept
  {
    CommaSeparated<SmallList<css::specified::SingleScrollTimelineName, 0>> namesList;
    CommaSeparated<SmallList<css::specified::ScrollTimelineAxis, 0>> axesList;

    do
    {
      // A valid scroll-timeline-name is required.
      if (auto name = Parse<css::specified::SingleScrollTimelineName>(tokens, state))
      {
        namesList->push_back(krys::move(*name));
      }
      else
      {
        return false;
      }

      // A scroll-timeline-axis is optional.
      if (tokens.Peek().Type() == TokenType::Comma || tokens.IsAtEnd())
      {
        axesList->push_back(DefaultTimelineAxis());
      }
      else if (auto axis = Parse<css::specified::ScrollTimelineAxis>(tokens, state))
      {
        axesList->push_back(krys::move(*axis));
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

    result.Add(PropertyId::ScrollTimelineName, krys::move(namesList));
    if (!axesList.empty())
    {
      result.Add(PropertyId::ScrollTimelineAxis, krys::move(axesList));
    }

    return true;
  }

  bool ConsumeViewTimelineShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                    ShorthandResult &result) noexcept
  {
    CommaSeparated<SmallList<css::specified::SingleScrollTimelineName, 0>> namesList;
    CommaSeparated<SmallList<css::specified::ScrollTimelineAxis, 0>> axesList;
    CommaSeparated<SmallList<css::specified::ViewTimelineInsetItem, 0>> insetsList;

    auto DefaultInsets = []
    {
      return css::specified::ViewTimelineInsetItem {.Start = keywords::Auto {}};
    };

    do
    {
      // A valid view-timeline-name is required.
      if (auto name = Parse<css::specified::SingleScrollTimelineName>(tokens, state))
      {
        namesList->push_back(krys::move(*name));
      }
      else
      {
        return false;
      }

      // Both a view-timeline-axis and a view-timeline-inset are optional.
      if (tokens.Peek().Type() != TokenType::Comma && !tokens.IsAtEnd())
      {
        auto axis = Parse<css::specified::ScrollTimelineAxis>(tokens, state);
        auto insets = Parse<css::specified::ViewTimelineInsetItem>(tokens, state);

        // Since the order of view-timeline-axis and view-timeline-inset is not guaranteed, let's try
        // view-timeline-axis again.
        if (!axis)
        {
          axis = Parse<css::specified::ScrollTimelineAxis>(tokens, state);
        }

        if (!axis && !insets)
        {
          return false;
        }

        if (axis)
        {
          axesList->push_back(krys::move(*axis));
        }
        else
        {
          axesList->push_back(DefaultTimelineAxis());
        }

        if (insets)
        {
          insetsList->push_back(krys::move(*insets));
        }
        else
        {
          insetsList->push_back(DefaultInsets());
        }
      }
      else
      {
        axesList->push_back(DefaultTimelineAxis());
        insetsList->push_back(DefaultInsets());
      }
    } while (ConsumeComma(tokens));

    if (namesList.empty())
    {
      return false;
    }

    result.Add(PropertyId::ViewTimelineName, krys::move(namesList));
    result.Add(PropertyId::ViewTimelineAxis, krys::move(axesList));
    result.Add(PropertyId::ViewTimelineInset, krys::move(insetsList));

    return true;
  }

  bool ConsumeAnimationRangeShorthand(TokenRange &tokens, PropertyParserState &state,
                                      const PropertyShorthand &, ShorthandResult &result) noexcept
  {
    CommaSeparated<SmallList<css::specified::SingleAnimationRangeStart, 0>> startList;
    CommaSeparated<SmallList<css::specified::SingleAnimationRangeEnd, 0>> endList;

    do
    {
      auto start = Parse<css::specified::SingleAnimationRangeStart>(tokens, state);
      if (!start)
      {
        return false;
      }
      tokens.DiscardWhitespace();

      Maybe<css::specified::SingleAnimationRangeEnd> end;
      if (tokens.IsAtEnd() || tokens.Peek().Type() == TokenType::Comma)
      {
        // From the spec: If <'animation-range-end'> is omitted and <'animation-range-start'> includes a
        // component, then animation-range-end is set to that same and 100%. Otherwise, any omitted longhand
        // is set to its initial value.
        using css::specified::SingleAnimationRangeEnd;
        if (const auto *named = std::get_if<css::specified::NamedAnimationRange>(&start->Value))
        {
          end = SingleAnimationRangeEnd {{css::specified::NamedAnimationRange {.Name = named->Name}}};
        }
        else
        {
          end = SingleAnimationRangeEnd {{keywords::Normal {}}};
        }
      }
      else
      {
        end = Parse<css::specified::SingleAnimationRangeEnd>(tokens, state);
        tokens.DiscardWhitespace();
        if (!end)
        {
          return false;
        }
      }

      startList->push_back(krys::move(*start));
      endList->push_back(krys::move(*end));
    } while (ConsumeComma(tokens));

    result.Add(PropertyId::AnimationRangeStart, krys::move(startList));
    result.Add(PropertyId::AnimationRangeEnd, krys::move(endList));

    return true;
  }
}
