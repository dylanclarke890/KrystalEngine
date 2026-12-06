/*
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/ScrollSnap/ScrollSnapParsing.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Specified/ScrollSnapAlign.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Specified/ScrollSnapType.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Pairs.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeScrollSnapType(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'scroll-snap-type'> = none | [ x | y | block | inline | both ] [ mandatory | proximity ]?
    // https://drafts.csswg.org/css-scroll-snap-1/#scroll-snap-type
    using css::specified::ScrollSnapType;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<ScrollSnapType>::Create(ScrollSnapType {keywords::None {}});
    }

    auto axis =
      MetaConsumer<keywords::X, keywords::Y, keywords::Block, keywords::Inline, keywords::Both>::Consume(
        tokens, state);
    if (!axis)
    {
      return nullptr;
    }

    // The default strictness, proximity, is left out so that the value serialises canonically.
    css::specified::ScrollSnapTypeAxis type {.Axis = krys::move(*axis)};
    if (auto strictness = ConsumeIdentRaw<ValueId::Mandatory, ValueId::Proximity>(tokens);
        strictness == ValueId::Mandatory)
    {
      type.Strictness = keywords::Mandatory {};
    }
    return TypedValue<ScrollSnapType>::Create(ScrollSnapType {krys::move(type)});
  }

  RefPtr<Value> ConsumeScrollSnapAlign(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::ScrollSnapAlign;
    auto align =
      ConsumeOneOrTwo<ScrollSnapAlign, keywords::None, keywords::Start, keywords::End, keywords::Center>(
        tokens, state);
    if (!align)
    {
      return nullptr;
    }
    return TypedValue<ScrollSnapAlign>::Create(krys::move(*align));
  }
}
