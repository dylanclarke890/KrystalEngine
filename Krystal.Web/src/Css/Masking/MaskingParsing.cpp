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

#include "Krystal.Web/Css/Masking/MaskingParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Backgrounds/BackgroundsParsing.hpp"
#include "Krystal.Web/Css/Borders/BordersParsing.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeMaskShorthand(TokenRange &tokens, PropertyParserState &state,
                            const PropertyShorthand &shorthand, ShorthandResult &result) noexcept
  {
    if (!ConsumeBackgroundShorthand(tokens, state, shorthand, result))
    {
      return false;
    }

    for (auto longhand : MaskBorderShorthand())
    {
      result.Add(longhand, null);
    }

    return true;
  }

  bool ConsumeMaskPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                    const PropertyShorthand &shorthand, ShorthandResult &result) noexcept
  {
    CommaSeparated<SmallList<css::specified::PositionX, 0>> x;
    CommaSeparated<SmallList<css::specified::PositionY, 0>> y;
    do
    {
      auto position = Parse<css::specified::Position>(tokens, state);
      if (!position)
      {
        return false;
      }

      auto [positionX, positionY] = Split(krys::move(*position));
      x->push_back(krys::move(positionX));
      y->push_back(krys::move(positionY));
    } while (ConsumeComma(tokens));

    auto longhands = shorthand.Properties();
    result.Add(longhands[0], krys::move(x));
    result.Add(longhands[1], krys::move(y));

    return true;
  }

  bool ConsumeMaskBorderShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                  ShorthandResult &result) noexcept
  {
    auto components = ConsumeBorderImageComponents(tokens, state);
    if (!components)
    {
      return false;
    }

    AddBorderImageLonghands(result, *components,
                            {PropertyId::MaskBorderSource, PropertyId::MaskBorderSlice,
                             PropertyId::MaskBorderWidth, PropertyId::MaskBorderOutset,
                             PropertyId::MaskBorderRepeat});

    return true;
  }
}
