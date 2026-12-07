/*
 * Copyright (C) 2024-2025 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Animation/Timelines/TimelineRangeValue.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"

namespace krys::web
{
  Maybe<css::specified::SingleAnimationRange>
    ParseTimelineRangeValue(TimelineRangeValue value, const RefPtr<web::Element> &element,
                            css::computed::SingleAnimationRangeType type) noexcept
  {
    if (!element)
    {
      return {};
    }

    Ref document = ShareRef(element->NodeDocument());
    auto parse = [&](const DOMString &text)
    {
      return css::parse_property::ParseSingleAnimationRange(text, document->CssParserContext(), type);
    };
    auto parseStyleValue = [&](const auto &value) -> Maybe<css::specified::SingleAnimationRange>
    {
      return value ? parse(value->ToString()) : null;
    };
    return krys::SwitchOn(
      value, [&](DOMString &rangeString) -> Maybe<css::specified::SingleAnimationRange>
      { return parse(rangeString); },
      [&](TimelineRangeOffset &rangeOffset) -> Maybe<css::specified::SingleAnimationRange>
      {
        auto range = parse(rangeOffset.RangeName);
        if (!range)
        {
          return parseStyleValue(rangeOffset.Offset);
        }
        // The name and the offset parse as one range.
        return rangeOffset.Offset ? parse(rangeOffset.RangeName + u8' ' + rangeOffset.Offset->ToString())
                                  : range;
      },
      [&](RefPtr<CSSKeywordValue> &rangeKeyword) -> Maybe<css::specified::SingleAnimationRange>
      { return parseStyleValue(rangeKeyword); },
      [&](RefPtr<CSSNumericValue> &rangeValue) -> Maybe<css::specified::SingleAnimationRange>
      { return parseStyleValue(rangeValue); });
  }
}
