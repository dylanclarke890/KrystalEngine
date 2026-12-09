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

#include "Krystal.Web/Css/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/Css/Contain/Specified/Contain.hpp"
#include "Krystal.Web/Css/Motion/Specified/RayFunction.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Position.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static Maybe<css::specified::RayFunction>
    ConsumeRayFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // ray( <angle> && <ray-size>? && contain? && [at <position>]? )
    // <ray-size> = closest-side | closest-corner | farthest-side | farthest-corner | sides
    // https://drafts.csswg.org/motion-1/#ray-function

    if (tokens.Peek().Type() != TokenType::Function || tokens.Peek().FunctionId() != ValueId::Ray)
    {
      return {};
    }

    auto copy = tokens;
    auto args = ConsumeFunction(copy);

    Maybe<css::specified::Angle<>> angle;
    Maybe<css::specified::RaySize> size;
    Maybe<keywords::Contain> contain;
    Maybe<css::specified::Position> position;

    auto ConsumeAngle = [&] -> bool
    {
      if (angle)
      {
        return false;
      }

      angle = Parse<css::specified::Angle<>>(args, state);
      return angle.has_value();
    };

    auto ConsumeSize = [&] -> bool
    {
      if (size)
      {
        return false;
      }

      size = Parse<css::specified::RaySize>(args, state);
      return size.has_value();
    };

    auto ConsumeContain = [&] -> bool
    {
      if (contain || !ConsumeIdent<ValueId::Contain>(args).has_value())
      {
        return false;
      }

      contain = keywords::Contain {};
      return true;
    };

    auto ConsumeAtPosition = [&] -> bool
    {
      if (position || !ConsumeIdent<ValueId::At>(args).has_value())
      {
        return false;
      }

      position = ConsumePosition(args, state);
      return position.has_value();
    };

    while (!args.IsAtEnd())
    {
      if (ConsumeAngle() || ConsumeSize() || ConsumeContain() || ConsumeAtPosition())
      {
        continue;
      }

      return {};
    }

    // The <angle> argument is the only one that is required.
    if (!angle)
    {
      return {};
    }

    tokens = copy;
    return css::specified::RayFunction {
      .Parameters = css::specified::Ray {krys::move(*angle),
                                         size.value_or(css::specified::RaySize {keywords::ClosestSide {}}),
                                         krys::move(contain), krys::move(position)}};
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::OffsetPath> Parse<specified::OffsetPath>::operator()(TokenRange &tokens,
                                                                        PropertyParserState &state,
                                                                        const NumberParsingOptions &) noexcept
  {
    using PathAndBox = specified::OffsetPath::PathAndBox;

    if (parse_property::ConsumeIdent<ValueId::None>(tokens))
    {
      return specified::OffsetPath {keywords::None {}};
    }

    // FIXME: It should be possible to consume both a <url> and <coord-box>.
    if (auto url = parse_property::ConsumeUrl(tokens, state, {}))
    {
      return specified::OffsetPath {PathAndBox {.Path = PathAndBox::Kind {krys::move(*url)}}};
    }

    auto copy = tokens;
    Maybe<PathAndBox::Kind> path;
    Maybe<specified::GeometryBox> box;
    while (!copy.IsAtEnd())
    {
      if (!path)
      {
        if (auto ray = parse_property::ConsumeRayFunction(copy, state))
        {
          path = PathAndBox::Kind {krys::move(*ray)};
          continue;
        }
        if (auto shape = css::Parse<specified::BasicShape>(copy, state))
        {
          // A path() has no fill rule here.
          if (const auto *function = std::get_if<specified::PathFunction>(&*shape);
              function && function->Parameters.FillRule)
          {
            return null;
          }
          path = PathAndBox::Kind {krys::move(*shape)};
          continue;
        }
      }
      // FIXME: The Motion Path spec calls for this to be a <coord-box>, not a <geometry-box>, the difference
      // being that the former does not contain "margin-box" as a valid term. However, the spec also has a few
      // examples using "margin-box", so there seems to be some abiguity to be resolved. See:
      // https://github.com/w3c/fxtf-drafts/issues/481.
      if (!box && (box = css::Parse<specified::GeometryBox>(copy, state)))
      {
        continue;
      }
      break;
    }
    if (!path && !box)
    {
      return null;
    }

    tokens = copy;
    // border-box is the default beside a path.
    if (path && box && HoldsAlternative<keywords::BorderBox>(*box))
    {
      box = null;
    }
    return specified::OffsetPath {PathAndBox {.Path = krys::move(path), .Box = krys::move(box)}};
  }
}
