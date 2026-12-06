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

#include "Krystal.Web/Css/Modules/Motion/MotionParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Masking/MaskingParsing.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetAnchor.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetPosition.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetRotate.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/RayFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Position.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static Maybe<css::specified::RaySize> RaySizeFromValueId(ValueId id) noexcept
  {
    switch (id)
    {
      case ValueId::ClosestSide:
      {
        return css::specified::RaySize {keywords::ClosestSide {}};
      }
      case ValueId::ClosestCorner:
      {
        return css::specified::RaySize {keywords::ClosestCorner {}};
      }
      case ValueId::FarthestSide:
      {
        return css::specified::RaySize {keywords::FarthestSide {}};
      }
      case ValueId::FarthestCorner:
      {
        return css::specified::RaySize {keywords::FarthestCorner {}};
      }
      case ValueId::Sides:
      {
        return css::specified::RaySize {keywords::Sides {}};
      }
      default:
      {
        return null;
      }
    }
  }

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

    auto args = ConsumeFunction(tokens);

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

      angle = MetaConsumer<css::specified::Angle<>>::Consume(args, state);
      return angle.has_value();
    };

    auto ConsumeSize = [&] -> bool
    {
      if (size)
      {
        return false;
      }

      size = ConsumeIdentUsingMapping(args, RaySizeFromValueId);
      return size.has_value();
    };

    auto ConsumeContain = [&] -> bool
    {
      if (contain || !ConsumeIdentRaw<ValueId::Contain>(args).has_value())
      {
        return false;
      }

      contain = keywords::Contain {};
      return true;
    };

    auto ConsumeAtPosition = [&] -> bool
    {
      if (position || !ConsumeIdentRaw<ValueId::At>(args).has_value())
      {
        return false;
      }

      position = ConsumePositionUnresolved(args, state);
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

    return css::specified::RayFunction {
      .Parameters = css::specified::Ray {krys::move(*angle),
                                         size.value_or(css::specified::RaySize {keywords::ClosestSide {}}),
                                         krys::move(contain), krys::move(position)}};
  }

  RefPtr<Value> ConsumeOffsetAnchor(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::OffsetAnchor;
    if (ConsumeIdentRaw<ValueId::Auto>(tokens))
    {
      return TypedValue<OffsetAnchor>::Create(OffsetAnchor {keywords::Auto {}});
    }
    if (auto position = ConsumePositionUnresolved(tokens, state))
    {
      return TypedValue<OffsetAnchor>::Create(OffsetAnchor {krys::move(*position)});
    }
    return nullptr;
  }

  RefPtr<Value> ConsumeOffsetPosition(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::OffsetPosition;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return TypedValue<OffsetPosition>::Create(OffsetPosition {keywords::Normal {}});
    }
    if (ConsumeIdentRaw<ValueId::Auto>(tokens))
    {
      return TypedValue<OffsetPosition>::Create(OffsetPosition {keywords::Auto {}});
    }
    if (auto position = ConsumePositionUnresolved(tokens, state))
    {
      return TypedValue<OffsetPosition>::Create(OffsetPosition {krys::move(*position)});
    }
    return nullptr;
  }

  RefPtr<Value> ConsumeOffsetRotate(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    css::specified::OffsetRotate rotate;
    while (!tokens.IsAtEnd())
    {
      if (!rotate.Modifier)
      {
        if (auto keyword = ConsumeIdentRaw<ValueId::Auto, ValueId::Reverse>(tokens))
        {
          if (*keyword == ValueId::Auto)
          {
            rotate.Modifier = keywords::Auto {};
          }
          else
          {
            rotate.Modifier = keywords::Reverse {};
          }
          continue;
        }
      }
      if (!rotate.Angle)
      {
        if ((rotate.Angle = MetaConsumer<css::specified::Angle<>>::Consume(tokens, state)))
        {
          continue;
        }
      }
      break;
    }
    if (!rotate.Modifier && !rotate.Angle)
    {
      return nullptr;
    }
    return TypedValue<css::specified::OffsetRotate>::Create(krys::move(rotate));
  }

  RefPtr<Value> ConsumeOffsetPath(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'offset-path'> = none | <offset-path> || <coord-box>
    // <offset-path> = <ray()> | <url> | <basic-shape>
    // https://drafts.csswg.org/motion-1/#propdef-offset-path
    using OffsetPathValue = TypedValue<css::specified::OffsetPath>;
    using PathAndBox = css::specified::OffsetPath::PathAndBox;

    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return OffsetPathValue::Create({keywords::None {}});
    }

    // FIXME: It should be possible to consume both a <url> and <coord-box>.
    if (auto url = ConsumeUrlRaw(tokens, state, {}))
    {
      return OffsetPathValue::Create({PathAndBox {.Path = PathAndBox::Kind {krys::move(*url)}}});
    }

    Maybe<PathAndBox::Kind> path;
    Maybe<css::specified::GeometryBox> box;
    while (!tokens.IsAtEnd())
    {
      if (!path)
      {
        if (auto ray = ConsumeRayFunction(tokens, state))
        {
          path = PathAndBox::Kind {krys::move(*ray)};
          continue;
        }
        if (auto shape = ConsumeBasicShape(tokens, state, PathParsingOption::RejectPathFillRule))
        {
          path = PathAndBox::Kind {krys::move(*shape)};
          continue;
        }
      }
      // FIXME: The Motion Path spec calls for this to be a <coord-box>, not a <geometry-box>, the difference
      // being that the former does not contain "margin-box" as a valid term. However, the spec also has a few
      // examples using "margin-box", so there seems to be some abiguity to be resolved. See:
      // https://github.com/w3c/fxtf-drafts/issues/481.
      if (!box && (box = ConsumeGeometryBox(tokens)))
      {
        continue;
      }
      break;
    }
    if (!path && !box)
    {
      return nullptr;
    }

    // border-box is the default beside a path.
    if (path && box && HoldsAlternative<keywords::BorderBox>(*box))
    {
      box = null;
    }
    return OffsetPathValue::Create({PathAndBox {.Path = krys::move(path), .Box = krys::move(box)}});
  }

  bool ConsumeOffsetShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                              PropertyParserResult &result) noexcept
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
    RefPtr<Value> offsetDistance;
    RefPtr<Value> offsetRotate;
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
    RefPtr<Value> offsetAnchor;
    if (ConsumeSlash(tokens))
    {
      // offset-anchor must follow the slash.
      if (!(offsetAnchor =
              PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::OffsetAnchor, state)))
      {
        return false;
      }
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::OffsetPath, krys::move(offsetPath));
    result.AddPropertyForCurrentShorthand(state, PropertyId::OffsetDistance, krys::move(offsetDistance));
    result.AddPropertyForCurrentShorthand(state, PropertyId::OffsetPosition, krys::move(offsetPosition));
    result.AddPropertyForCurrentShorthand(state, PropertyId::OffsetAnchor, krys::move(offsetAnchor));
    result.AddPropertyForCurrentShorthand(state, PropertyId::OffsetRotate, krys::move(offsetRotate));

    return tokens.IsAtEnd();
  }
}
