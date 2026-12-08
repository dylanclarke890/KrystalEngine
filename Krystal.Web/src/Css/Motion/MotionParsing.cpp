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

#include "Krystal.Web/Css/Motion/MotionParsing.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetAnchor.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetPosition.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetRotate.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeOffsetShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                              ShorthandResult &result) noexcept
  {
    // The offset shorthand is defined as:
    // [ <'offset-position'>?
    //   [ <'offset-path'>
    //     [ <'offset-distance'> || <'offset-rotate'> ]?
    //   ]?
    // ]!
    // [ / <'offset-anchor'> ]?

    // Parse out offset-position.
    auto offsetPosition =
      PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::OffsetPosition, state);

    // Parse out offset-path.
    auto offsetPath = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::OffsetPath, state);

    // Either one of offset-position and offset-path must be present.
    if (!offsetPosition && !offsetPath)
    {
      return false;
    }

    // Only parse offset-distance and offset-rotate if offset-path is specified.
    Maybe<Property> offsetDistance;
    Maybe<Property> offsetRotate;
    if (offsetPath)
    {
      // Try to parse offset-distance first. If successful, parse the following offset-rotate.
      // Otherwise, parse in the reverse order.
      if ((offsetDistance =
             PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::OffsetDistance, state)))
      {
        offsetRotate = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::OffsetRotate, state);
      }
      else
      {
        offsetRotate = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::OffsetRotate, state);
        offsetDistance =
          PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::OffsetDistance, state);
      }
    }

    // Parse out offset-anchor. Only parse if the prefix slash is present.
    Maybe<Property> offsetAnchor;
    if (ConsumeSlash(tokens))
    {
      // offset-anchor must follow the slash.
      if (!(offsetAnchor =
              PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::OffsetAnchor, state)))
      {
        return false;
      }
    }

    result.Add(PropertyId::OffsetPath, krys::move(offsetPath));
    result.Add(PropertyId::OffsetDistance, krys::move(offsetDistance));
    result.Add(PropertyId::OffsetPosition, krys::move(offsetPosition));
    result.Add(PropertyId::OffsetAnchor, krys::move(offsetAnchor));
    result.Add(PropertyId::OffsetRotate, krys::move(offsetRotate));

    return true;
  }
}
