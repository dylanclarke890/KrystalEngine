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
#include "Krystal.Web/Css/Align/AlignParsing.hpp"
#include "Krystal.Web/Css/Align/Specified/Alignment.hpp"
#include "Krystal.Web/Css/Align/Specified/GapGutter.hpp"
#include "Krystal.Web/Css/AnchorPosition/AnchorPositionParsing.hpp"
#include "Krystal.Web/Css/AnchorPosition/PositionTryParsing.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/AnchorNames.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/NameScope.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionAnchor.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionTryFallback.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionVisibility.hpp"
#include "Krystal.Web/Css/Animations/AnimationsParsing.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationKeywords.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationName.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationTiming.hpp"
#include "Krystal.Web/Css/Backgrounds/BackgroundsParsing.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundAttachment.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/FillBox.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/RepeatStyle.hpp"
#include "Krystal.Web/Css/Borders/BordersParsing.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderRadius.hpp"
#include "Krystal.Web/Css/Borders/Specified/BoxShadowProperty.hpp"
#include "Krystal.Web/Css/Borders/Specified/CornerShapeValue.hpp"
#include "Krystal.Web/Css/Borders/Specified/LineWidth.hpp"
#include "Krystal.Web/Css/Box/BoxParsing.hpp"
#include "Krystal.Web/Css/Box/Specified/MarginEdge.hpp"
#include "Krystal.Web/Css/Box/Specified/MarginTrim.hpp"
#include "Krystal.Web/Css/Break/BreakParsing.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Color/ColorInterpolationMethodParsing.hpp"
#include "Krystal.Web/Css/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Color/Specified/ColorOrAuto.hpp"
#include "Krystal.Web/Css/Color/Specified/OpacityValue.hpp"
#include "Krystal.Web/Css/ColorAdjust/ColorAdjustParsing.hpp"
#include "Krystal.Web/Css/ColorAdjust/Specified/ColorScheme.hpp"
#include "Krystal.Web/Css/ColorHDR/Specified/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/Compositing/Specified/BackgroundBlendMode.hpp"
#include "Krystal.Web/Css/Contain/ContainParsing.hpp"
#include "Krystal.Web/Css/Contain/Specified/Contain.hpp"
#include "Krystal.Web/Css/Contain/Specified/ContainerNames.hpp"
#include "Krystal.Web/Css/Content/ContentParsing.hpp"
#include "Krystal.Web/Css/Content/Specified/Content.hpp"
#include "Krystal.Web/Css/Content/Specified/Quotes.hpp"
#include "Krystal.Web/Css/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleDescriptors.hpp"
#include "Krystal.Web/Css/CSS2/Specified/ZIndex.hpp"
#include "Krystal.Web/Css/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/Display/DisplayParsing.hpp"
#include "Krystal.Web/Css/Display/Specified/Display.hpp"
#include "Krystal.Web/Css/Easing/EasingParsing.hpp"
#include "Krystal.Web/Css/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/FillStroke/FillStrokeParsing.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/FilterEffects/FilterEffectsParsing.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Flexbox/FlexboxParsing.hpp"
#include "Krystal.Web/Css/Flexbox/Specified/FlexBasis.hpp"
#include "Krystal.Web/Css/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFaceDescriptors.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFaceSources.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFeatureSettings.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontPalette.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontSizeAdjust.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariantAlternates.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariantEastAsian.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariantLigatures.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariantNumeric.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontVariationSettings.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontWidth.hpp"
#include "Krystal.Web/Css/Fonts/Specified/OverrideColors.hpp"
#include "Krystal.Web/Css/Fonts/Specified/UnicodeRanges.hpp"
#include "Krystal.Web/Css/Grid/GridParsing.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridAutoFlow.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridLine.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridNamedAreaMap.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTemplateAreas.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Grid/Specified/ItemTolerance.hpp"
#include "Krystal.Web/Css/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Inline/InlineParsing.hpp"
#include "Krystal.Web/Css/Inline/Specified/BaselineShift.hpp"
#include "Krystal.Web/Css/Inline/Specified/InitialLetter.hpp"
#include "Krystal.Web/Css/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/Css/Inline/Specified/TextEdge.hpp"
#include "Krystal.Web/Css/Inline/Specified/VerticalAlign.hpp"
#include "Krystal.Web/Css/Lists/ListsParsing.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterDirectives.hpp"
#include "Krystal.Web/Css/Lists/Specified/ListStyleType.hpp"
#include "Krystal.Web/Css/Masking/MaskingParsing.hpp"
#include "Krystal.Web/Css/Masking/Specified/Clip.hpp"
#include "Krystal.Web/Css/Masking/Specified/ClipPath.hpp"
#include "Krystal.Web/Css/Masking/Specified/GeometryBox.hpp"
#include "Krystal.Web/Css/Masking/Specified/MaskLayerKeywords.hpp"
#include "Krystal.Web/Css/MathML/MathMLParsing.hpp"
#include "Krystal.Web/Css/MathML/Specified/MathDepth.hpp"
#include "Krystal.Web/Css/Motion/MotionParsing.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetAnchor.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetPosition.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetRotate.hpp"
#include "Krystal.Web/Css/Multicol/MulticolParsing.hpp"
#include "Krystal.Web/Css/Overflow/OverflowParsing.hpp"
#include "Krystal.Web/Css/Overflow/Specified/BlockEllipsis.hpp"
#include "Krystal.Web/Css/Overflow/Specified/MaximumLines.hpp"
#include "Krystal.Web/Css/Overflow/Specified/ScrollbarGutter.hpp"
#include "Krystal.Web/Css/PointerEvents/PointerEventsParsing.hpp"
#include "Krystal.Web/Css/PointerEvents/Specified/TouchAction.hpp"
#include "Krystal.Web/Css/Position/PositionParsing.hpp"
#include "Krystal.Web/Css/Position/Specified/InsetEdge.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyShorthandFunctions.hpp"
#include "Krystal.Web/Css/PropertiesValuesApi/Specified/PropertyDescriptors.hpp"
#include "Krystal.Web/Css/Rhythm/RhythmParsing.hpp"
#include "Krystal.Web/Css/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleScrollTimelineName.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"
#include "Krystal.Web/Css/Scrollbars/ScrollbarsParsing.hpp"
#include "Krystal.Web/Css/Scrollbars/Specified/ScrollbarColor.hpp"
#include "Krystal.Web/Css/ScrollSnap/ScrollSnapParsing.hpp"
#include "Krystal.Web/Css/ScrollSnap/Specified/ScrollSnapAlign.hpp"
#include "Krystal.Web/Css/ScrollSnap/Specified/ScrollSnapType.hpp"
#include "Krystal.Web/Css/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Shapes/Specified/PathFunction.hpp"
#include "Krystal.Web/Css/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/Css/Sizing/SizingParsing.hpp"
#include "Krystal.Web/Css/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/Css/Sizing/Specified/ContainIntrinsicSize.hpp"
#include "Krystal.Web/Css/Sizing/Specified/MaximumSize.hpp"
#include "Krystal.Web/Css/Sizing/Specified/PreferredSize.hpp"
#include "Krystal.Web/Css/Speech/Specified/SpeakAs.hpp"
#include "Krystal.Web/Css/Speech/SpeechParsing.hpp"
#include "Krystal.Web/Css/SVG/Specified/SVGMarkerResource.hpp"
#include "Krystal.Web/Css/SVG/Specified/SVGPaint.hpp"
#include "Krystal.Web/Css/SVG/Specified/SVGPaintOrder.hpp"
#include "Krystal.Web/Css/SVG/Specified/SVGPathData.hpp"
#include "Krystal.Web/Css/SVG/SVGParsing.hpp"
#include "Krystal.Web/Css/Syntax/Parsing/Syntax.hpp"
#include "Krystal.Web/Css/Syntax/Parsing/UnicodeRange.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Syntax/TokenRangeGuard.hpp"
#include "Krystal.Web/Css/Tables/Specified/BorderSpacing.hpp"
#include "Krystal.Web/Css/Tables/TablesParsing.hpp"
#include "Krystal.Web/Css/Text/Specified/HangingPunctuation.hpp"
#include "Krystal.Web/Css/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Text/Specified/TabSize.hpp"
#include "Krystal.Web/Css/Text/Specified/TextAutospace.hpp"
#include "Krystal.Web/Css/Text/Specified/TextIndent.hpp"
#include "Krystal.Web/Css/Text/Specified/TextSpacing.hpp"
#include "Krystal.Web/Css/Text/Specified/TextTransform.hpp"
#include "Krystal.Web/Css/Text/TextParsing.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextDecorationLine.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextDecorationThickness.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextEmphasisPosition.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextEmphasisStyle.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextShadowProperty.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextUnderlinePosition.hpp"
#include "Krystal.Web/Css/TextDecoration/TextDecorationParsing.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Rotate.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Scale.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Translate.hpp"
#include "Krystal.Web/Css/Transforms/TransformsParsing.hpp"
#include "Krystal.Web/Css/Transitions/Specified/SingleTransitionProperty.hpp"
#include "Krystal.Web/Css/Transitions/Specified/TransitionBehavior.hpp"
#include "Krystal.Web/Css/Transitions/TransitionsParsing.hpp"
#include "Krystal.Web/Css/UI/Specified/Cursor.hpp"
#include "Krystal.Web/Css/UI/UIParsing.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/AnglePercentageDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Attr.hpp"
#include "Krystal.Web/Css/Values/Parsing/FlexDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/FrequencyDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Position.hpp"
#include "Krystal.Web/Css/Values/Parsing/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Values/Parsing/PrimitiveLengthPercentage.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ratio.hpp"
#include "Krystal.Web/Css/Values/Parsing/ResolutionDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Specified.hpp"
#include "Krystal.Web/Css/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Values/Parsing/TimeDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Attr.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveLengthPercentage.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveNumbers.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveNumeric.hpp"
#include "Krystal.Web/Css/Values/Specified/Ratio.hpp"
#include "Krystal.Web/Css/Values/Specified/StringOrAuto.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Variables/VariableData.hpp"
#include "Krystal.Web/Css/Viewport/Specified/Zoom.hpp"
#include "Krystal.Web/Css/WillChange/Specified/WillChange.hpp"
#include "Krystal.Web/Css/WillChange/WillChangeParsing.hpp"
#include "Krystal.Web/Css/WritingModes/WritingModesParsing.hpp"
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

      Array<Maybe<Property>, 6> longhands;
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

      auto right = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[1], state);
      Maybe<Property> bottom;
      Maybe<Property> left;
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
  };
}
