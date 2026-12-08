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

#include "Krystal.Web/Css/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static Maybe<css::specified::ScrollFunction>
    ConsumeScrollFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <scroll()> = scroll( [ <scroller> || <axis> ]? )
    // <scroller> = root | nearest | self
    // https://drafts.csswg.org/scroll-animations-1/#scroll-notation
    auto copy = tokens;
    auto args = ConsumeFunction(copy);

    Maybe<css::specified::Scroller> scroller;
    Maybe<css::specified::ScrollTimelineAxis> axis;
    (void)ConsumeAnyOrder(args, state, scroller, axis);
    if (!args.IsAtEnd())
    {
      return null;
    }

    if (scroller && HoldsAlternative<keywords::Nearest>(*scroller))
    {
      scroller = null;
    }
    if (axis && HoldsAlternative<keywords::Block>(*axis))
    {
      axis = null;
    }
    tokens = copy;
    return css::specified::ScrollFunction {.Parameters = {scroller, axis}};
  }

  KRYS_NODISCARD static Maybe<css::specified::ViewFunction>
    ConsumeViewFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <view()> = view( [ <axis> || <'view-timeline-inset'> ]? )
    // https://drafts.csswg.org/scroll-animations-1/#view-notation
    auto copy = tokens;
    auto args = ConsumeFunction(copy);

    Maybe<css::specified::ScrollTimelineAxis> axis;
    (void)ConsumeAnyOrder(args, state, axis);
    auto insets = Parse<css::specified::ViewTimelineInsetItem>(args, state);
    // The axis may come after the insets.
    (void)ConsumeAnyOrder(args, state, axis);
    if (!args.IsAtEnd())
    {
      return null;
    }

    if (axis && HoldsAlternative<keywords::Block>(*axis))
    {
      axis = null;
    }
    if (insets && !insets->End && HoldsAlternative<keywords::Auto>(insets->Start))
    {
      insets = null;
    }
    tokens = copy;
    return css::specified::ViewFunction {.Parameters = {axis, krys::move(insets)}};
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::SingleAnimationTimeline>
    Parse<specified::SingleAnimationTimeline>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                          const NumberParsingOptions &) noexcept
  {
    using specified::SingleAnimationTimeline;
    auto timelineOf = [](auto timeline) -> Maybe<SingleAnimationTimeline>
    {
      return SingleAnimationTimeline {krys::move(timeline)};
    };

    if (tokens.Peek().FunctionId() == ValueId::Scroll)
    {
      auto scroll = parse_property::ConsumeScrollFunction(tokens, state);
      return scroll ? timelineOf(krys::move(*scroll)) : null;
    }
    if (tokens.Peek().FunctionId() == ValueId::View)
    {
      auto view = parse_property::ConsumeViewFunction(tokens, state);
      return view ? timelineOf(krys::move(*view)) : null;
    }
    if (parse_property::ConsumeIdent<ValueId::Auto>(tokens))
    {
      return timelineOf(keywords::Auto {});
    }
    if (parse_property::ConsumeIdent<ValueId::None>(tokens))
    {
      return timelineOf(keywords::None {});
    }
    if (auto name = parse_property::ConsumeDashedIdent(tokens))
    {
      return timelineOf(CustomIdentifier {CSSOMStringAtom {*name}});
    }
    return null;
  }
}
