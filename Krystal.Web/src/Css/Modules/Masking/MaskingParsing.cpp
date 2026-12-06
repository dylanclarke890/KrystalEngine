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

#include "Krystal.Web/Css/Modules/Masking/MaskingParsing.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/BackgroundsParsing.hpp"
#include "Krystal.Web/Css/Modules/Borders/BordersParsing.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/Clip.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/ClipPath.hpp"
#include "Krystal.Web/Css/Modules/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Position.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValueListBuilder.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeClip(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::Clip;
    if (ConsumeIdentRaw<ValueId::Auto>(tokens))
    {
      return TypedValue<Clip>::Create(Clip {keywords::Auto {}});
    }

    // rect() = rect( [ <length> | auto ]#{4} | [ <length> | auto ]{4} )
    // "<top>, <right>, <bottom>, and <left> may either have a <length> value or auto."
    // https://drafts.csswg.org/css-masking-1/#funcdef-clip-rect
    if (tokens.Peek().FunctionId() != ValueId::Rect)
    {
      return nullptr;
    }

    auto rangeCopy = tokens;
    TokenRange args = ConsumeFunction(rangeCopy);

    auto consumeEdge = [&] -> Maybe<css::specified::ClipEdge>
    {
      if (ConsumeIdentRaw<ValueId::Auto>(args))
      {
        return css::specified::ClipEdge {keywords::Auto {}};
      }
      if (auto length = MetaConsumer<css::specified::Length<>>::Consume(args, state))
      {
        return css::specified::ClipEdge {krys::move(*length)};
      }
      return null;
    };

    // Support both rect(t, r, b, l) and rect(t r b l).
    //
    // "User agents must support separation with commas, but may also support
    //  separation without commas (but not a combination), because a previous
    //  revision of this specification was ambiguous in this respect"
    auto top = consumeEdge();
    if (!top)
    {
      return nullptr;
    }

    bool needsComma = ConsumeComma(args);

    auto right = consumeEdge();
    if (!right || (needsComma && !ConsumeComma(args)))
    {
      return nullptr;
    }

    auto bottom = consumeEdge();
    if (!bottom || (needsComma && !ConsumeComma(args)))
    {
      return nullptr;
    }

    auto left = consumeEdge();
    if (!left || !args.IsAtEnd())
    {
      return nullptr;
    }

    tokens = rangeCopy;
    return TypedValue<Clip>::Create(
      Clip {css::specified::ClipRect {CommaSeparatedRectEdges<css::specified::ClipEdge> {
        krys::move(*top), krys::move(*right), krys::move(*bottom), krys::move(*left)}}});
  }

  Maybe<css::specified::GeometryBox> ConsumeGeometryBox(TokenRange &tokens) noexcept
  {
    auto keyword =
      ConsumeIdentRaw<ValueId::ContentBox, ValueId::PaddingBox, ValueId::BorderBox, ValueId::MarginBox,
                      ValueId::FillBox, ValueId::StrokeBox, ValueId::ViewBox>(tokens);
    if (!keyword)
    {
      return null;
    }
    switch (*keyword)
    {
      case ValueId::ContentBox: return css::specified::GeometryBox {keywords::ContentBox {}};
      case ValueId::PaddingBox: return css::specified::GeometryBox {keywords::PaddingBox {}};
      case ValueId::BorderBox:  return css::specified::GeometryBox {keywords::BorderBox {}};
      case ValueId::MarginBox:  return css::specified::GeometryBox {keywords::MarginBox {}};
      case ValueId::FillBox:    return css::specified::GeometryBox {keywords::FillBox {}};
      case ValueId::StrokeBox:  return css::specified::GeometryBox {keywords::StrokeBox {}};
      default:                  return css::specified::GeometryBox {keywords::ViewBox {}};
    }
  }

  RefPtr<Value> ConsumeClipPath(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'clip-path'> = none | <clip-source> | [ <basic-shape> || <geometry-box> ]
    // <clip-source> = <url>
    // https://drafts.csswg.org/css-masking-1/#propdef-clip-path
    using ClipPathValue = TypedValue<css::specified::ClipPath>;

    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return ClipPathValue::Create({keywords::None {}});
    }

    if (auto url = ConsumeUrlRaw(tokens, state, {}))
    {
      return ClipPathValue::Create({krys::move(*url)});
    }

    Maybe<css::specified::BasicShape> shape;
    Maybe<css::specified::GeometryBox> box;
    while (!tokens.IsAtEnd())
    {
      if (!shape && (shape = ConsumeBasicShape(tokens, state, {})))
      {
        continue;
      }
      if (!box && (box = ConsumeGeometryBox(tokens)))
      {
        continue;
      }
      break;
    }
    if (!shape && !box)
    {
      return nullptr;
    }

    // border-box is the default beside a shape.
    if (shape && box && HoldsAlternative<keywords::BorderBox>(*box))
    {
      box = null;
    }
    return ClipPathValue::Create(
      {css::specified::ClipPath::ShapeAndBox {.Shape = krys::move(shape), .Box = krys::move(box)}});
  }

  bool ConsumeMaskShorthand(TokenRange &tokens, PropertyParserState &state,
                            const PropertyShorthand &shorthand, PropertyParserResult &result) noexcept
  {
    if (!ConsumeBackgroundShorthand(tokens, state, shorthand, result))
    {
      return false;
    }

    for (auto longhand : MaskBorderShorthand())
    {
      result.AddPropertyForCurrentShorthand(state, longhand, nullptr);
    }

    return true;
  }

  bool ConsumeMaskPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                    const PropertyShorthand &shorthand, PropertyParserResult &result) noexcept
  {
    ValueListBuilder x;
    ValueListBuilder y;
    do
    {
      auto position = ConsumePositionUnresolved(tokens, state);
      if (!position)
      {
        return false;
      }

      auto [positionX, positionY] = Split(krys::move(*position));
      x.push_back(TypedValue<css::specified::PositionX>::Create(krys::move(positionX)));
      y.push_back(TypedValue<css::specified::PositionY>::Create(krys::move(positionY)));
    } while (ConsumeComma(tokens));

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    RefPtr<Value> resultX;
    RefPtr<Value> resultY;
    if (x.size() == 1uz)
    {
      resultX = krys::move(x[0]);
      resultY = krys::move(y[0]);
    }
    else
    {
      resultX = ValueList::CreateCommaSeparated(krys::move(x));
      resultY = ValueList::CreateCommaSeparated(krys::move(y));
    }

    auto longhands = shorthand.Properties();
    result.AddPropertyForCurrentShorthand(state, longhands[0], krys::move(resultX));
    result.AddPropertyForCurrentShorthand(state, longhands[1], krys::move(resultY));

    return true;
  }

  bool ConsumeMaskBorderShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                  PropertyParserResult &result) noexcept
  {
    auto components = ConsumeBorderImageComponents(tokens, state);
    if (!components)
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::MaskBorderSource,
                                          krys::move(components->Source));
    result.AddPropertyForCurrentShorthand(state, PropertyId::MaskBorderSlice, krys::move(components->Slice));
    result.AddPropertyForCurrentShorthand(state, PropertyId::MaskBorderWidth, krys::move(components->Width));
    result.AddPropertyForCurrentShorthand(state, PropertyId::MaskBorderOutset,
                                          krys::move(components->Outset));
    result.AddPropertyForCurrentShorthand(state, PropertyId::MaskBorderRepeat,
                                          krys::move(components->Repeat));

    return true;
  }
}
