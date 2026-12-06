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

#include "Krystal.Web/Css/Modules/UI/UIParsing.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/UI/Specified/Cursor.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValueListBuilder.hpp"
#include "Krystal.Web/Css/Values/ValuePair.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeCursor(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <cursor> = [ [ <url> | <url-set> ] [<x> <y>]? ]#? [ auto | default | none | context-menu | help |
    // pointer | progress | wait | cell | crosshair | text | vertical-text | alias | copy | move | no-drop |
    // not-allowed | grab | grabbing | e-resize | n-resize | ne-resize | nw-resize | s-resize | se-resize |
    // sw-resize | w-resize | ew-resize | ns-resize | nesw-resize | nwse-resize | col-resize | row-resize |
    // all-scroll | zoom-in | zoom-out ] https://drafts.csswg.org/css-ui/#propdef-cursor

    using css::specified::Cursor;
    CommaSeparatedList<css::specified::CursorImage> images;
    while (auto image =
             ConsumeImageRaw(tokens, state, {AllowedImageType::UrlFunction, AllowedImageType::ImageSet}))
    {
      Maybe<SpaceSeparatedPair<css::specified::Number<>>> hotSpot;
      if (auto x = MetaConsumer<css::specified::Number<>>::Consume(tokens, state))
      {
        auto y = MetaConsumer<css::specified::Number<>>::Consume(tokens, state);
        if (!y)
        {
          return nullptr;
        }

        hotSpot = SpaceSeparatedPair<css::specified::Number<>> {krys::move(*x), krys::move(*y)};
      }

      images.Value.push_back(
        css::specified::CursorImage {.Source = krys::move(*image), .HotSpot = krys::move(hotSpot)});
      if (!ConsumeComma(tokens))
      {
        return nullptr;
      }
    }

    ValueId id = tokens.Peek().ValueId();
    if (id == ValueId::Hand)
    {
      if (state.Context.Mode != ParserMode::HTMLQuirks) // Non-standard behavior
      {
        return nullptr;
      }

      id = ValueId::Pointer;
    }
    else if (tokens.Peek().Type() != TokenType::Ident
             || !((id >= ValueId::Auto && id <= ValueId::ZoomOut) || id == ValueId::Copy
                  || id == ValueId::None))
    {
      return nullptr;
    }

    tokens.Discard();
    tokens.DiscardWhitespace();
    return TypedValue<Cursor>::Create(Cursor {.Images = krys::move(images), .Predefined = {id}});
  }
}
