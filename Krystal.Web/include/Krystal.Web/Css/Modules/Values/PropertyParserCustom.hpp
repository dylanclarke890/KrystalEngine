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
#include "Krystal.Web/Css/Modules/Align/Specified/Alignment.hpp"
#include "Krystal.Web/Css/Modules/Align/Specified/GapGutter.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/AnchorPositionParsing.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/PositionTryParsing.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/AnchorNames.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/NameScope.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionAnchor.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionTryFallback.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionVisibility.hpp"
#include "Krystal.Web/Css/Modules/Animations/AnimationsParsing.hpp"
#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationKeywords.hpp"
#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationName.hpp"
#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationTiming.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/BackgroundsParsing.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundAttachment.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/FillBox.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/RepeatStyle.hpp"
#include "Krystal.Web/Css/Modules/Borders/BordersParsing.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderRadius.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BoxShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/CornerShapeValue.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/LineWidth.hpp"
#include "Krystal.Web/Css/Modules/Box/BoxParsing.hpp"
#include "Krystal.Web/Css/Modules/Box/Specified/MarginEdge.hpp"
#include "Krystal.Web/Css/Modules/Box/Specified/MarginTrim.hpp"
#include "Krystal.Web/Css/Modules/Break/BreakParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorInterpolationMethodParsing.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ColorOrAuto.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/OpacityValue.hpp"
#include "Krystal.Web/Css/Modules/ColorAdjust/ColorAdjustParsing.hpp"
#include "Krystal.Web/Css/Modules/ColorAdjust/Specified/ColorScheme.hpp"
#include "Krystal.Web/Css/Modules/ColorHDR/Specified/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/Modules/Compositing/Specified/BackgroundBlendMode.hpp"
#include "Krystal.Web/Css/Modules/Contain/ContainParsing.hpp"
#include "Krystal.Web/Css/Modules/Contain/Specified/Contain.hpp"
#include "Krystal.Web/Css/Modules/Contain/Specified/ContainerNames.hpp"
#include "Krystal.Web/Css/Modules/Content/ContentParsing.hpp"
#include "Krystal.Web/Css/Modules/Content/Specified/Content.hpp"
#include "Krystal.Web/Css/Modules/Content/Specified/Quotes.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/Specified/CounterStyleDescriptors.hpp"
#include "Krystal.Web/Css/Modules/CSS2/Specified/ZIndex.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/Modules/Display/DisplayParsing.hpp"
#include "Krystal.Web/Css/Modules/Display/Specified/Display.hpp"
#include "Krystal.Web/Css/Modules/Easing/EasingParsing.hpp"
#include "Krystal.Web/Css/Modules/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/FillStrokeParsing.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/FilterEffectsParsing.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Modules/Flexbox/FlexboxParsing.hpp"
#include "Krystal.Web/Css/Modules/Flexbox/Specified/FlexBasis.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFaceDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFaceSources.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFeatureSettings.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontPalette.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontSizeAdjust.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantAlternates.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantEastAsian.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantLigatures.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantNumeric.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariationSettings.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWidth.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/OverrideColors.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/UnicodeRanges.hpp"
#include "Krystal.Web/Css/Modules/Grid/GridParsing.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridAutoFlow.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridLine.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridNamedAreaMap.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTemplateAreas.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/ItemTolerance.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Modules/Inline/InlineParsing.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/BaselineShift.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/InitialLetter.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/LineBoxContain.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/TextEdge.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/VerticalAlign.hpp"
#include "Krystal.Web/Css/Modules/Lists/ListsParsing.hpp"
#include "Krystal.Web/Css/Modules/Lists/Specified/CounterDirectives.hpp"
#include "Krystal.Web/Css/Modules/Lists/Specified/ListStyleType.hpp"
#include "Krystal.Web/Css/Modules/Masking/MaskingParsing.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/Clip.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/ClipPath.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/GeometryBox.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/MaskLayerKeywords.hpp"
#include "Krystal.Web/Css/Modules/MathML/MathMLParsing.hpp"
#include "Krystal.Web/Css/Modules/MathML/Specified/MathDepth.hpp"
#include "Krystal.Web/Css/Modules/Motion/MotionParsing.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetAnchor.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetPosition.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetRotate.hpp"
#include "Krystal.Web/Css/Modules/Multicol/MulticolParsing.hpp"
#include "Krystal.Web/Css/Modules/Overflow/OverflowParsing.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Specified/BlockEllipsis.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Specified/MaximumLines.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Specified/ScrollbarGutter.hpp"
#include "Krystal.Web/Css/Modules/PointerEvents/PointerEventsParsing.hpp"
#include "Krystal.Web/Css/Modules/PointerEvents/Specified/TouchAction.hpp"
#include "Krystal.Web/Css/Modules/Position/PositionParsing.hpp"
#include "Krystal.Web/Css/Modules/Position/Specified/InsetEdge.hpp"
#include "Krystal.Web/Css/Modules/PropertiesValuesApi/Specified/PropertyDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Rhythm/RhythmParsing.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/SingleScrollTimelineName.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"
#include "Krystal.Web/Css/Modules/Scrollbars/ScrollbarsParsing.hpp"
#include "Krystal.Web/Css/Modules/Scrollbars/Specified/ScrollbarColor.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/ScrollSnapParsing.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Specified/ScrollSnapAlign.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Specified/ScrollSnapType.hpp"
#include "Krystal.Web/Css/Modules/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/PathFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/Css/Modules/Sizing/SizingParsing.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/ContainIntrinsicSize.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/MaximumSize.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/PreferredSize.hpp"
#include "Krystal.Web/Css/Modules/Speech/Specified/SpeakAs.hpp"
#include "Krystal.Web/Css/Modules/Speech/SpeechParsing.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGGlyphOrientation.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGMarkerResource.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGPaint.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGPaintOrder.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGPathData.hpp"
#include "Krystal.Web/Css/Modules/SVG/SVGParsing.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Parsing/Syntax.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Parsing/UnicodeRange.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRangeGuard.hpp"
#include "Krystal.Web/Css/Modules/Tables/Specified/BorderSpacing.hpp"
#include "Krystal.Web/Css/Modules/Tables/TablesParsing.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/HangingPunctuation.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TabSize.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextAutospace.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextIndent.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextSpacing.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextTransform.hpp"
#include "Krystal.Web/Css/Modules/Text/TextParsing.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextDecorationThickness.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextEmphasisPosition.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextEmphasisStyle.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextUnderlinePosition.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/TextDecorationParsing.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Rotate.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Scale.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Translate.hpp"
#include "Krystal.Web/Css/Modules/Transforms/TransformsParsing.hpp"
#include "Krystal.Web/Css/Modules/Transitions/Specified/SingleTransitionProperty.hpp"
#include "Krystal.Web/Css/Modules/Transitions/Specified/TransitionBehavior.hpp"
#include "Krystal.Web/Css/Modules/Transitions/TransitionsParsing.hpp"
#include "Krystal.Web/Css/Modules/UI/Specified/Cursor.hpp"
#include "Krystal.Web/Css/Modules/UI/UIParsing.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnglePercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Attr.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/FlexDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/FrequencyDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Position.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveLengthPercentage.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ratio.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/ResolutionDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Specified.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TimeDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Attr.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLengthPercentage.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumbers.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Ratio.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/StringOrAuto.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableData.hpp"
#include "Krystal.Web/Css/Modules/Viewport/Specified/Zoom.hpp"
#include "Krystal.Web/Css/Modules/WillChange/Specified/WillChange.hpp"
#include "Krystal.Web/Css/Modules/WillChange/WillChangeParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyShorthandFunctions.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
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
