// Copyright 2015 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2022 Apple Inc. All rights reserved.
// Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//    * Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
//    * Neither the name of Google Inc. nor the names of its
// contributors may be used to endorse or promote products derived from
// this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Align/AlignParsing.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/AnchorPositionParsing.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/PositionTryParsing.hpp"
#include "Krystal.Web/Css/Modules/Animations/AnimationsParsing.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/BackgroundsParsing.hpp"
#include "Krystal.Web/Css/Modules/Borders/BordersParsing.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderRadius.hpp"
#include "Krystal.Web/Css/Modules/Box/BoxParsing.hpp"
#include "Krystal.Web/Css/Modules/Break/BreakParsing.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorInterpolationMethodParsing.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/ColorAdjust/ColorAdjustParsing.hpp"
#include "Krystal.Web/Css/Modules/Contain/ContainParsing.hpp"
#include "Krystal.Web/Css/Modules/Content/ContentParsing.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/Modules/Display/DisplayParsing.hpp"
#include "Krystal.Web/Css/Modules/Easing/EasingParsing.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/FilterEffectsParsing.hpp"
#include "Krystal.Web/Css/Modules/Flexbox/FlexboxParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Grid/GridParsing.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridNamedAreaMap.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Modules/Inline/InlineParsing.hpp"
#include "Krystal.Web/Css/Modules/Lists/ListsParsing.hpp"
#include "Krystal.Web/Css/Modules/Masking/MaskingParsing.hpp"
#include "Krystal.Web/Css/Modules/Motion/MotionParsing.hpp"
#include "Krystal.Web/Css/Modules/Multicol/MulticolParsing.hpp"
#include "Krystal.Web/Css/Modules/Overflow/OverflowParsing.hpp"
#include "Krystal.Web/Css/Modules/Rhythm/RhythmParsing.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "Krystal.Web/Css/Modules/Scrollbars/ScrollbarsParsing.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/ScrollSnapParsing.hpp"
#include "Krystal.Web/Css/Modules/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Modules/Text/TextParsing.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/TextDecorationParsing.hpp"
#include "Krystal.Web/Css/Modules/Transforms/TransformsParsing.hpp"
#include "Krystal.Web/Css/Modules/Transitions/TransitionsParsing.hpp"
#include "Krystal.Web/Css/Modules/UI/UIParsing.hpp"
#include "Krystal.Web/Css/Modules/WillChange/WillChangeParsing.hpp"
#include "Krystal.Web/Css/Properties/Consumers/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/AnglePercentageDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/Attr.hpp"
#include "Krystal.Web/Css/Properties/Consumers/FlexDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/FrequencyDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/Ident.hpp"
#include "Krystal.Web/Css/Properties/Consumers/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/List.hpp"
#include "Krystal.Web/Css/Properties/Consumers/MetaConsumer.hpp"
#include "Krystal.Web/Css/Properties/Consumers/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/MetaResolver.hpp"
#include "Krystal.Web/Css/Properties/Consumers/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/Percentage.hpp"
#include "Krystal.Web/Css/Properties/Consumers/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/Position.hpp"
#include "Krystal.Web/Css/Properties/Consumers/Primitives.hpp"
#include "Krystal.Web/Css/Properties/Consumers/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Properties/Consumers/Ratio.hpp"
#include "Krystal.Web/Css/Properties/Consumers/ResolutionDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/String.hpp"
#include "Krystal.Web/Css/Properties/Consumers/SVG.hpp"
#include "Krystal.Web/Css/Properties/Consumers/Syntax.hpp"
#include "Krystal.Web/Css/Properties/Consumers/TimeDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/UnicodeRange.hpp"
#include "Krystal.Web/Css/Properties/Consumers/Url.hpp"
#include "Krystal.Web/Css/Properties/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/Properties/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Properties/PropertyShorthandFunctions.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Syntax/TokenRangeGuard.hpp"
#include "Krystal.Web/Css/Values/GridLineNamesValue.hpp"
#include "Krystal.Web/Css/Values/GridTemplateAreasValue.hpp"
#include "Krystal.Web/Css/Values/OffsetRotateValue.hpp"
#include "Krystal.Web/Css/Values/PositionValue.hpp"
#include "Krystal.Web/Css/Values/Primitives/NumericTypesValueCreation.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/QuadValue.hpp"
#include "Krystal.Web/Css/Values/TransformListValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValuePair.hpp"
#include <ranges>

namespace krys::web::css
{
  using namespace parse_property;

  class PropertyParserCustom
  {
  public:
    KRYS_NODISCARD static bool ConsumeStandardSpaceSeparatedShorthand(TokenRange &tokens,
                                                                      PropertyParserState &state,
                                                                      const PropertyShorthand &shorthand,
                                                                      PropertyParserResult &result) noexcept
    {
      krys_debug_assert(state.CurrentProperty == shorthand.Id());
      krys_debug_assert(shorthand.Size() <= 6); // Existing shorthands have at most 6 longhands.

      Array<RefPtr<Value>, 6> longhands;
      auto shorthandProperties = shorthand.Properties();

      do
      {
        bool foundLonghand = false;
        for (size_t i = 0uz; !foundLonghand && i < shorthand.Properties().size(); ++i)
        {
          if (longhands[i])
          {
            continue;
          }

          longhands[i] = PropertyParsing::ParseStylePropertyLonghand(tokens, shorthandProperties[i], state);

          if (longhands[i])
          {
            foundLonghand = true;
          }
        }

        if (!foundLonghand)
        {
          return false;
        }
      } while (!tokens.IsAtEnd());

      for (size_t i = 0uz; i < shorthand.Size(); ++i)
      {
        result.AddPropertyForCurrentShorthand(state, shorthandProperties[i], krys::move(longhands[i]));
      }

      return true;
    }

    KRYS_NODISCARD static bool ConsumeCoalescingPairShorthand(TokenRange &tokens, PropertyParserState &state,
                                                              const PropertyShorthand &shorthand,
                                                              PropertyParserResult &result) noexcept
    {
      krys_debug_assert(state.CurrentProperty == shorthand.Id());
      krys_debug_assert(shorthand.Size() == 2uz);

      auto longhands = shorthand.Properties();
      auto start = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[0], state);
      if (!start)
      {
        return false;
      }

      auto end = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[1], state);
      auto endImplicit = IsImplicit(!end);
      if (endImplicit == IsImplicit::Yes)
      {
        end = start;
      }

      result.AddPropertyForCurrentShorthand(state, longhands[0], krys::move(start));
      result.AddPropertyForCurrentShorthand(state, longhands[1], krys::move(end), endImplicit);

      return tokens.IsAtEnd();
    }

    KRYS_NODISCARD static bool ConsumeCoalescingQuadShorthand(TokenRange &tokens, PropertyParserState &state,
                                                              const PropertyShorthand &shorthand,
                                                              PropertyParserResult &result) noexcept
    {
      krys_debug_assert(state.CurrentProperty == shorthand.Id());
      krys_debug_assert(shorthand.Size() == 4uz);

      auto longhands = shorthand.Properties();
      auto top = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[0], state);
      if (!top)
      {
        return false;
      }

      RefPtr right = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[1], state);
      RefPtr<Value> bottom;
      RefPtr<Value> left;
      if (right)
      {
        bottom = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[2], state);
        if (bottom)
        {
          left = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[3], state);
        }
      }

      auto rightImplicit = IsImplicit(!right);
      auto bottomImplicit = IsImplicit(!bottom);
      auto leftImplicit = IsImplicit(!left);

      if (rightImplicit == IsImplicit::Yes)
      {
        right = top;
      }

      if (bottomImplicit == IsImplicit::Yes)
      {
        bottom = top;
      }

      if (leftImplicit == IsImplicit::Yes)
      {
        left = right;
      }

      result.AddPropertyForCurrentShorthand(state, longhands[0], krys::move(top));
      result.AddPropertyForCurrentShorthand(state, longhands[1], krys::move(right), rightImplicit);
      result.AddPropertyForCurrentShorthand(state, longhands[2], krys::move(bottom), bottomImplicit);
      result.AddPropertyForCurrentShorthand(state, longhands[3], krys::move(left), leftImplicit);

      return tokens.IsAtEnd();
    }

    KRYS_NODISCARD static bool ConsumeMarkerShorthand(TokenRange &tokens, PropertyParserState &state,
                                                      const PropertyShorthand &,
                                                      PropertyParserResult &result) noexcept
    {
      auto marker = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::MarkerStart, state);
      if (!marker || !tokens.IsAtEnd())
      {
        return false;
      }

      Ref<Value> markerRef = krys::move(marker);

      result.AddPropertyForCurrentShorthand(state, PropertyId::MarkerStart, markerRef);
      result.AddPropertyForCurrentShorthand(state, PropertyId::MarkerMid, markerRef);
      result.AddPropertyForCurrentShorthand(state, PropertyId::MarkerEnd, krys::move(markerRef));

      return true;
    }
  };
}
