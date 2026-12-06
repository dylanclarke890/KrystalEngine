/*
 * Copyright (C) 2007, 2008, 2009, 2010, 2011, 2012 Apple Inc. All rights reserved.
 * Copyright (C) 2012 Google Inc. All rights reserved.
 * Copyright (C) 2012, 2013 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER “AS IS” AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Transforms/Computed/TransformFunction.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/FunctionValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Css/Values/TransformListValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  KRYS_NODISCARD static css::computed::TranslateLengthPercentage
    ResolveAsTranslateLengthPercentage(const css::PrimitiveValue &primitiveValue,
                                       BuilderState &state) noexcept
  {
    // FIXME: This should use `ConvertCSSValueToStyle<TranslateLengthPercentage>`, but
    // doing so breaks transforms/hittest-translated-content-off-to-infinity-and-back.html, due to it clamping
    // between style::MinValueForCssLength/style::MaxValueForCssLength.

    auto &conversionData = state.CssToLengthConversionData();
    if (primitiveValue.IsLength())
    {
      return css::computed::TranslateLengthPercentage::Fixed {
        static_cast<float>(primitiveValue.ResolveAsLength<double>(conversionData))};
    }
    if (primitiveValue.IsPercentage())
    {
      return css::computed::TranslateLengthPercentage::Percentage {
        primitiveValue.ResolveAsPercentage<float>(conversionData)};
    }
    if (primitiveValue.IsCalc())
    {
      return css::computed::TranslateLengthPercentage::Calc {
        primitiveValue.CalcValue()->CreateCalculationValue(conversionData, css::SymbolTable {})};
    }

    state.SetCurrentPropertyInvalidAtComputedValueTime();
    return 0_css_px;
  }

  KRYS_NODISCARD static css::computed::Length<>
    ResolveAsTranslateLength(const css::PrimitiveValue &primitiveValue, BuilderState &state) noexcept
  {
    // FIXME: This should use `ConvertCSSValueToStyle<style::Length<>>`, but doing so
    // breaks transforms/hittest-translated-content-off-to-infinity-and-back.html, due to it clamping between
    // style::MinValueForCssLength/style::MaxValueForCssLength.

    auto &conversionData = state.CssToLengthConversionData();
    if (primitiveValue.IsLength())
    {
      return css::computed::Length<> {
        static_cast<float>(primitiveValue.ResolveAsLength<double>(conversionData))};
    }

    state.SetCurrentPropertyInvalidAtComputedValueTime();
    return 0_css_px;
  }

  // MARK: Matrix
  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateMatrixTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-1/#funcdef-transform-matrix
    // matrix() = matrix( <number>#{6} )

    auto function = RequiredFunctionDowncast<css::ValueId::Matrix, css::PrimitiveValue, 6>(state, value);
    if (!function)
    {
      return {};
    }

    auto zoom = state.CssToLengthConversionData().Zoom();
    return css::computed::TransformFunction(css::computed::MatrixFunction {
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[0]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[1]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[2]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[3]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[4]).Value * zoom,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[5]).Value * zoom});
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateMatrix3dTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-matrix3d
    // matrix3d() = matrix3d( <number>#{16} )

    auto function = RequiredFunctionDowncast<css::ValueId::Matrix3d, css::PrimitiveValue, 16>(state, value);
    if (!function)
    {
      return {};
    }

    TransformationMatrix matrix(
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[0]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[1]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[2]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[3]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[4]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[5]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[6]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[7]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[8]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[9]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[10]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[11]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[12]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[13]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[14]).Value,
      ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[15]).Value);
    matrix.Zoom(state.CssToLengthConversionData().Zoom());

    return css::computed::TransformFunction(css::computed::Matrix3DFunction(matrix));
  }

  // MARK: Rotate
  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateRotateTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-1/#funcdef-transform-rotate
    // rotate() = rotate( [ <angle> | <zero> ] )

    auto function = RequiredFunctionDowncast<css::ValueId::Rotate, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto x = 0_css_number;
    auto y = 0_css_number;
    auto z = 1_css_number;
    auto angle = ConvertCSSValueToStyle<css::computed::Angle<>>(state, (*function)[0]);

    return css::computed::TransformFunction(css::computed::RotateFunction {x, y, z, angle},
                                            css::computed::TransformFunctionType::Rotate);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateRotate3dTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-rotate3d
    // rotate3d() = rotate3d( <number> , <number> , <number> , [ <angle> | <zero> ] )

    auto function = RequiredFunctionDowncast<css::ValueId::Rotate3d, css::PrimitiveValue, 4>(state, value);
    if (!function)
    {
      return {};
    }

    auto x = ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[0]);
    auto y = ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[1]);
    auto z = ConvertCSSValueToStyle<css::computed::Number<>>(state, (*function)[2]);
    auto angle = ConvertCSSValueToStyle<css::computed::Angle<>>(state, (*function)[3]);

    return css::computed::TransformFunction(css::computed::RotateFunction {x, y, z, angle},
                                            css::computed::TransformFunctionType::Rotate3D);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateRotateXTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-rotatex
    // rotateX() = rotateX( [ <angle> | <zero> ] )

    auto function = RequiredFunctionDowncast<css::ValueId::RotateX, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto x = 1_css_number;
    auto y = 0_css_number;
    auto z = 0_css_number;
    auto angle = ConvertCSSValueToStyle<css::computed::Angle<>>(state, (*function)[0]);

    return css::computed::TransformFunction(css::computed::RotateFunction {x, y, z, angle},
                                            css::computed::TransformFunctionType::RotateX);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateRotateYTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-rotatey
    // rotateY() = rotateY( [ <angle> | <zero> ] )

    auto function = RequiredFunctionDowncast<css::ValueId::RotateY, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto x = 0_css_number;
    auto y = 1_css_number;
    auto z = 0_css_number;
    auto angle = ConvertCSSValueToStyle<css::computed::Angle<>>(state, (*function)[0]);

    return css::computed::TransformFunction(css::computed::RotateFunction {x, y, z, angle},
                                            css::computed::TransformFunctionType::RotateY);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateRotateZTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-rotatez
    // rotateZ() = rotateZ( [ <angle> | <zero> ] )

    auto function = RequiredFunctionDowncast<css::ValueId::RotateZ, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto x = 0_css_number;
    auto y = 0_css_number;
    auto z = 1_css_number;
    auto angle = ConvertCSSValueToStyle<css::computed::Angle<>>(state, (*function)[0]);

    return css::computed::TransformFunction(css::computed::RotateFunction {x, y, z, angle},
                                            css::computed::TransformFunctionType::RotateZ);
  }

  // MARK: Skew
  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateSkewTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-1/#funcdef-transform-skew
    // skew() = skew( [ <angle> | <zero> ] , [ <angle> | <zero> ]? )

    auto function = RequiredFunctionDowncast<css::ValueId::Skew, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto angleX = ConvertCSSValueToStyle<css::computed::Angle<>>(state, (*function)[0]);
    auto angleY = function->size() > 1 ? ConvertCSSValueToStyle<css::computed::Angle<>>(state, (*function)[1])
                                       : css::computed::Angle<> {0_css_deg};

    return css::computed::TransformFunction(css::computed::SkewFunction {angleX, angleY},
                                            css::computed::TransformFunctionType::Skew);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateSkewXTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-1/#funcdef-transform-skewx
    // skewX() = skewX( [ <angle> | <zero> ] )

    auto function = RequiredFunctionDowncast<css::ValueId::SkewX, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto angleX = ConvertCSSValueToStyle<css::computed::Angle<>>(state, (*function)[0]);
    auto angleY = 0_css_deg;

    return css::computed::TransformFunction(css::computed::SkewFunction {angleX, angleY},
                                            css::computed::TransformFunctionType::SkewX);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateSkewYTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-1/#funcdef-transform-skewy
    // skewY() = skewY( [ <angle> | <zero> ] )

    auto function = RequiredFunctionDowncast<css::ValueId::SkewY, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto angleX = 0_css_deg;
    auto angleY = ConvertCSSValueToStyle<css::computed::Angle<>>(state, (*function)[0]);

    return css::computed::TransformFunction(css::computed::SkewFunction {angleX, angleY},
                                            css::computed::TransformFunctionType::SkewY);
  }

  // MARK: Scale
  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateScaleTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-scale
    // scale() = scale( [ <number> | <percentage> ]#{1,2} )

    auto function = RequiredFunctionDowncast<css::ValueId::Scale, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto sx =
      ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*function)[0]);
    auto sy =
      function->size() > 1
        ? ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*function)[1])
        : sx;
    auto sz = 1_css_number;

    return css::computed::TransformFunction(css::computed::ScaleFunction {sx, sy, sz},
                                            css::computed::TransformFunctionType::Scale);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateScale3dTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-scale3d
    // scale3d() = scale3d( [ <number> | <percentage> ]#{3} )

    auto function = RequiredFunctionDowncast<css::ValueId::Scale3d, css::PrimitiveValue, 3>(state, value);
    if (!function)
    {
      return {};
    }

    auto sx =
      ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*function)[0]);
    auto sy =
      ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*function)[1]);
    auto sz =
      ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*function)[2]);

    return css::computed::TransformFunction(css::computed::ScaleFunction {sx, sy, sz},
                                            css::computed::TransformFunctionType::Scale3D);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateScaleXTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-scalex
    // scaleX() = scaleX( [ <number> | <percentage> ] )

    auto function = RequiredFunctionDowncast<css::ValueId::ScaleX, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto sx =
      ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*function)[0]);
    auto sy = 1_css_number;
    auto sz = 1_css_number;

    return css::computed::TransformFunction(css::computed::ScaleFunction {sx, sy, sz},
                                            css::computed::TransformFunctionType::ScaleX);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateScaleYTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-scaley
    // scaleY() = scaleY( [ <number> | <percentage> ] )

    auto function = RequiredFunctionDowncast<css::ValueId::ScaleY, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto sx = 1_css_number;
    auto sy =
      ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*function)[0]);
    auto sz = 1_css_number;

    return css::computed::TransformFunction(css::computed::ScaleFunction {sx, sy, sz},
                                            css::computed::TransformFunctionType::ScaleY);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateScaleZTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-scalez
    // scaleZ() = scaleZ( [ <number> | <percentage> ] )

    auto function = RequiredFunctionDowncast<css::ValueId::ScaleZ, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto sx = 1_css_number;
    auto sy = 1_css_number;
    auto sz =
      ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*function)[0]);

    return css::computed::TransformFunction(css::computed::ScaleFunction {sx, sy, sz},
                                            css::computed::TransformFunctionType::ScaleZ);
  }

  // MARK: Translate
  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateTranslateTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-1/#funcdef-transform-translate
    // translate() = translate( <length-percentage> , <length-percentage>? )

    auto function = RequiredFunctionDowncast<css::ValueId::Translate, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto tx = ResolveAsTranslateLengthPercentage((*function)[0], state);
    auto ty = function->size() > 1 ? ResolveAsTranslateLengthPercentage((*function)[1], state)
                                   : css::computed::TranslateLengthPercentage {0_css_px};
    auto tz = 0_css_px;

    return css::computed::TransformFunction(
      css::computed::TranslateFunction {krys::move(tx), krys::move(ty), krys::move(tz)},
      css::computed::TransformFunctionType::Translate);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateTranslate3dTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-translate3d
    // translate3d() = translate3d( <length-percentage> , <length-percentage> , <length> )

    auto function = RequiredFunctionDowncast<css::ValueId::Translate3d, css::PrimitiveValue, 3>(state, value);
    if (!function)
    {
      return {};
    }

    auto tx = ResolveAsTranslateLengthPercentage((*function)[0], state);
    auto ty = ResolveAsTranslateLengthPercentage((*function)[1], state);
    auto tz = ResolveAsTranslateLength((*function)[2], state);

    return css::computed::TransformFunction(
      css::computed::TranslateFunction {krys::move(tx), krys::move(ty), krys::move(tz)},
      css::computed::TransformFunctionType::Translate3D);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateTranslateXTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-1/#funcdef-transform-translatex
    // translateX() = translateX( <length-percentage> )

    auto function = RequiredFunctionDowncast<css::ValueId::TranslateX, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto tx = ResolveAsTranslateLengthPercentage((*function)[0], state);
    auto ty = 0_css_px;
    auto tz = 0_css_px;

    return css::computed::TransformFunction(
      css::computed::TranslateFunction {krys::move(tx), krys::move(ty), krys::move(tz)},
      css::computed::TransformFunctionType::TranslateX);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateTranslateYTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-1/#funcdef-transform-translatey
    // translateY() = translateY( <length-percentage> )

    auto function = RequiredFunctionDowncast<css::ValueId::TranslateY, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto tx = 0_css_px;
    auto ty = ResolveAsTranslateLengthPercentage((*function)[0], state);
    auto tz = 0_css_px;

    return css::computed::TransformFunction(
      css::computed::TranslateFunction {krys::move(tx), krys::move(ty), krys::move(tz)},
      css::computed::TransformFunctionType::TranslateY);
  }

  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreateTranslateZTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-translatez
    // translateZ() = translateZ( <length> )

    auto function = RequiredFunctionDowncast<css::ValueId::TranslateZ, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto tx = 0_css_px;
    auto ty = 0_css_px;
    auto tz = ResolveAsTranslateLength((*function)[0], state);

    return css::computed::TransformFunction(
      css::computed::TranslateFunction {krys::move(tx), krys::move(ty), krys::move(tz)},
      css::computed::TransformFunctionType::TranslateZ);
  }

  // MARK: Perspective
  KRYS_NODISCARD static Maybe<css::computed::TransformFunction>
    CreatePerspectiveTransformFunction(const css::FunctionValue &value, BuilderState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#funcdef-perspective
    // perspective() = perspective( [ <length [0,∞]> | none ] )

    auto function = RequiredFunctionDowncast<css::ValueId::Perspective, css::PrimitiveValue, 1>(state, value);
    if (!function)
    {
      return {};
    }

    auto &parameter = (*function)[0];
    if (parameter.IsValueId())
    {
      krys_debug_assert(parameter.ValueId() == css::ValueId::None);
      return css::computed::TransformFunction(css::computed::PerspectiveFunction {css::keywords::None {}});
    }

    if (parameter.IsLength())
    {
      return css::computed::TransformFunction(css::computed::PerspectiveFunction {
        ConvertCSSValueToStyle<css::computed::Length<css::NonNegative>>(state, parameter)});
    }

    // FIXME: Support for <number> parameters for `perspective` is a quirk that should go away when 3d
    // transforms are finalized.
    return css::computed::TransformFunction(
      css::computed::PerspectiveFunction {css::computed::Length<css::NonNegative> {
        ConvertCSSValueToStyle<css::computed::Number<css::NonNegative, float>>(state, parameter).Value}});
  }

  // MARK: - Conversion
  css::computed::TransformFunction
    CSSValueConversion<css::computed::TransformFunction>::operator()(BuilderState &state,
                                                                     const css::Value &value) noexcept
  {
    auto transform = RequiredDowncast<css::FunctionValue>(state, value);
    if (!transform)
    {
      return css::computed::TransformFunction(css::computed::MatrixFunction {});
    }

    auto makeFunction = [](Maybe<css::computed::TransformFunction> &&function)
    {
      if (!function)
      {
        return css::computed::TransformFunction(css::computed::MatrixFunction {});
      }
      return krys::move(*function);
    };

    switch (transform->Name())
    {
      case css::ValueId::Matrix:    return makeFunction(CreateMatrixTransformFunction(*transform, state));
      case css::ValueId::Matrix3d:  return makeFunction(CreateMatrix3dTransformFunction(*transform, state));
      case css::ValueId::Rotate:    return makeFunction(CreateRotateTransformFunction(*transform, state));
      case css::ValueId::Rotate3d:  return makeFunction(CreateRotate3dTransformFunction(*transform, state));
      case css::ValueId::RotateX:   return makeFunction(CreateRotateXTransformFunction(*transform, state));
      case css::ValueId::RotateY:   return makeFunction(CreateRotateYTransformFunction(*transform, state));
      case css::ValueId::RotateZ:   return makeFunction(CreateRotateZTransformFunction(*transform, state));
      case css::ValueId::Skew:      return makeFunction(CreateSkewTransformFunction(*transform, state));
      case css::ValueId::SkewX:     return makeFunction(CreateSkewXTransformFunction(*transform, state));
      case css::ValueId::SkewY:     return makeFunction(CreateSkewYTransformFunction(*transform, state));
      case css::ValueId::Scale:     return makeFunction(CreateScaleTransformFunction(*transform, state));
      case css::ValueId::Scale3d:   return makeFunction(CreateScale3dTransformFunction(*transform, state));
      case css::ValueId::ScaleX:    return makeFunction(CreateScaleXTransformFunction(*transform, state));
      case css::ValueId::ScaleY:    return makeFunction(CreateScaleYTransformFunction(*transform, state));
      case css::ValueId::ScaleZ:    return makeFunction(CreateScaleZTransformFunction(*transform, state));
      case css::ValueId::Translate: return makeFunction(CreateTranslateTransformFunction(*transform, state));
      case css::ValueId::Translate3d:
        return makeFunction(CreateTranslate3dTransformFunction(*transform, state));
      case css::ValueId::TranslateX:
        return makeFunction(CreateTranslateXTransformFunction(*transform, state));
      case css::ValueId::TranslateY:
        return makeFunction(CreateTranslateYTransformFunction(*transform, state));
      case css::ValueId::TranslateZ:
        return makeFunction(CreateTranslateZTransformFunction(*transform, state));
      case css::ValueId::Perspective:
        return makeFunction(CreatePerspectiveTransformFunction(*transform, state));
      default: break;
    }

    krys_unreachable();
  }

  Ref<css::Value> CSSValueCreation<css::computed::TransformFunction>::operator()(
    css::ValuePool &pool, const RenderStyle &style, const css::computed::TransformFunction &value) noexcept
  {
    auto translateLength = [&](const auto &length) -> Ref<css::Value>
    {
      if (length.IsKnownZero())
      {
        return CreateCSSValue(pool, style, css::computed::Length<> {0_css_px});
      }

      return CreateCSSValue(pool, style, length);
    };

    auto includeLength = [](const auto &length) -> bool
    {
      return !length.IsKnownZero() || length.IsPercent();
    };

    const auto &function = value;
    switch (function.GetType())
    {
      case css::computed::TransformFunctionType::TranslateX:
        return css::FunctionValue::Create(
          css::ValueId::TranslateX, translateLength(function.Get<css::computed::TranslateFunction>().X));
      case css::computed::TransformFunctionType::TranslateY:
        return css::FunctionValue::Create(
          css::ValueId::TranslateY, translateLength(function.Get<css::computed::TranslateFunction>().Y));
      case css::computed::TransformFunctionType::TranslateZ:
        return css::FunctionValue::Create(
          css::ValueId::TranslateZ, translateLength(function.Get<css::computed::TranslateFunction>().Z));
      case css::computed::TransformFunctionType::Translate:
      case css::computed::TransformFunctionType::Translate3D:
      {
        auto &translate = function.Get<css::computed::TranslateFunction>();
        if (!function.Is3DOperation())
        {
          if (!includeLength(translate.Y))
          {
            return css::FunctionValue::Create(css::ValueId::Translate, translateLength(translate.X));
          }
          return css::FunctionValue::Create(css::ValueId::Translate, translateLength(translate.X),
                                            translateLength(translate.Y));
        }
        return css::FunctionValue::Create(css::ValueId::Translate3d, translateLength(translate.X),
                                          translateLength(translate.Y), translateLength(translate.Z));
      }
      case css::computed::TransformFunctionType::ScaleX:
        return css::FunctionValue::Create(
          css::ValueId::ScaleX, CreateCSSValue(pool, style, function.Get<css::computed::ScaleFunction>().X));
      case css::computed::TransformFunctionType::ScaleY:
        return css::FunctionValue::Create(
          css::ValueId::ScaleY, CreateCSSValue(pool, style, function.Get<css::computed::ScaleFunction>().Y));
      case css::computed::TransformFunctionType::ScaleZ:
        return css::FunctionValue::Create(
          css::ValueId::ScaleZ, CreateCSSValue(pool, style, function.Get<css::computed::ScaleFunction>().Z));
      case css::computed::TransformFunctionType::Scale:
      case css::computed::TransformFunctionType::Scale3D:
      {
        auto &scale = function.Get<css::computed::ScaleFunction>();
        if (!function.Is3DOperation())
        {
          if (scale.X == scale.Y)
          {
            return css::FunctionValue::Create(css::ValueId::Scale, CreateCSSValue(pool, style, scale.X));
          }
          return css::FunctionValue::Create(css::ValueId::Scale, CreateCSSValue(pool, style, scale.X),
                                            CreateCSSValue(pool, style, scale.Y));
        }
        return css::FunctionValue::Create(css::ValueId::Scale3d, CreateCSSValue(pool, style, scale.X),
                                          CreateCSSValue(pool, style, scale.Y),
                                          CreateCSSValue(pool, style, scale.Z));
      }
      case css::computed::TransformFunctionType::RotateX:
        return css::FunctionValue::Create(
          css::ValueId::RotateX,
          CreateCSSValue(pool, style, function.Get<css::computed::RotateFunction>().Angle));
      case css::computed::TransformFunctionType::RotateY:
        return css::FunctionValue::Create(
          css::ValueId::RotateY,
          CreateCSSValue(pool, style, function.Get<css::computed::RotateFunction>().Angle));
      case css::computed::TransformFunctionType::RotateZ:
        return css::FunctionValue::Create(
          css::ValueId::RotateZ,
          CreateCSSValue(pool, style, function.Get<css::computed::RotateFunction>().Angle));
      case css::computed::TransformFunctionType::Rotate:
        return css::FunctionValue::Create(
          css::ValueId::Rotate,
          CreateCSSValue(pool, style, function.Get<css::computed::RotateFunction>().Angle));
      case css::computed::TransformFunctionType::Rotate3D:
      {
        auto &rotate = function.Get<css::computed::RotateFunction>();
        return css::FunctionValue::Create(css::ValueId::Rotate3d, CreateCSSValue(pool, style, rotate.X),
                                          CreateCSSValue(pool, style, rotate.Y),
                                          CreateCSSValue(pool, style, rotate.Z),
                                          CreateCSSValue(pool, style, rotate.Angle));
      }
      case css::computed::TransformFunctionType::SkewX:
        return css::FunctionValue::Create(
          css::ValueId::SkewX,
          CreateCSSValue(pool, style, function.Get<css::computed::SkewFunction>().AngleX));
      case css::computed::TransformFunctionType::SkewY:
        return css::FunctionValue::Create(
          css::ValueId::SkewY,
          CreateCSSValue(pool, style, function.Get<css::computed::SkewFunction>().AngleY));
      case css::computed::TransformFunctionType::Skew:
      {
        auto &skew = function.Get<css::computed::SkewFunction>();
        if (skew.AngleY.IsZero())
        {
          return css::FunctionValue::Create(css::ValueId::Skew, CreateCSSValue(pool, style, skew.AngleX));
        }
        return css::FunctionValue::Create(css::ValueId::Skew, CreateCSSValue(pool, style, skew.AngleX),
                                          CreateCSSValue(pool, style, skew.AngleY));
      }
      case css::computed::TransformFunctionType::Perspective:
        return css::FunctionValue::Create(
          css::ValueId::Perspective,
          CreateCSSValue(pool, style, function.Get<css::computed::PerspectiveFunction>().Distance));
      case css::computed::TransformFunctionType::Matrix:
      case css::computed::TransformFunctionType::Matrix3D:
      {
        TransformationMatrix transform;
        function.Apply(transform, {});
        return CreateCSSValue(pool, style, transform);
      }
    }

    krys_unreachable();
  }

  Ref<css::Value>
    CSSValueCreation<TransformationMatrix>::operator()(css::ValuePool &, const RenderStyle &style,
                                                       const TransformationMatrix &transform) noexcept
  {
    auto zoom = style.UsedZoom();
    if (transform.IsAffine())
    {
      double values[] = {transform.A(), transform.B(),        transform.C(),
                         transform.D(), transform.E() / zoom, transform.F() / zoom};
      css::ValueListBuilder arguments;
      for (auto value : values)
      {
        arguments.push_back(css::PrimitiveValue::Create(value));
      }
      return css::FunctionValue::Create(css::ValueId::Matrix, krys::move(arguments));
    }

    double values[] = {
      transform.M11(),        transform.M12(),        transform.M13(),        transform.M14() * zoom,
      transform.M21(),        transform.M22(),        transform.M23(),        transform.M24() * zoom,
      transform.M31(),        transform.M32(),        transform.M33(),        transform.M34() * zoom,
      transform.M41() / zoom, transform.M42() / zoom, transform.M43() / zoom, transform.M44()};
    css::ValueListBuilder arguments;
    for (auto value : values)
    {
      arguments.push_back(css::PrimitiveValue::Create(value));
    }
    return css::FunctionValue::Create(css::ValueId::Matrix3d, krys::move(arguments));
  }

  // MARK: - Serialization
  void Serialiser<css::computed::TransformFunction>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::TransformFunction &value) noexcept
  {
    auto translateLength = [&](const auto &length)
    {
      if (length.IsKnownZero())
      {
        Serialise(builder, context, style, css::computed::Length<> {0_css_px});
      }
      else
      {
        Serialise(builder, context, style, length);
      }
    };

    auto includeLength = [](const auto &length) -> bool
    {
      return !length.IsKnownZero() || length.IsPercent();
    };

    const auto &function = value;
    switch (function.GetType())
    {
      case css::computed::TransformFunctionType::TranslateX:
        builder.Append(css::ToString(css::ValueId::TranslateX));
        builder.Append(u8'(');
        translateLength(function.Get<css::computed::TranslateFunction>().X);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::TranslateY:
        builder.Append(css::ToString(css::ValueId::TranslateY));
        builder.Append(u8'(');
        translateLength(function.Get<css::computed::TranslateFunction>().Y);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::TranslateZ:
        builder.Append(css::ToString(css::ValueId::TranslateZ));
        builder.Append(u8'(');
        translateLength(function.Get<css::computed::TranslateFunction>().Z);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::Translate:
      case css::computed::TransformFunctionType::Translate3D:
      {
        auto &translate = function.Get<css::computed::TranslateFunction>();
        if (!function.Is3DOperation())
        {
          if (!includeLength(translate.Y))
          {
            builder.Append(css::ToString(css::ValueId::Translate));
            builder.Append(u8'(');
            translateLength(translate.X);
            builder.Append(u8')');
            return;
          }
          builder.Append(css::ToString(css::ValueId::Translate));
          builder.Append(u8'(');
          translateLength(translate.X);
          builder.Append(u8", ");
          translateLength(translate.Y);
          builder.Append(u8')');
          return;
        }
        builder.Append(css::ToString(css::ValueId::Translate3d));
        builder.Append(u8'(');
        translateLength(translate.X);
        builder.Append(u8", ");
        translateLength(translate.Y);
        builder.Append(u8", ");
        translateLength(translate.Z);
        builder.Append(u8')');
        return;
      }
      case css::computed::TransformFunctionType::ScaleX:
        builder.Append(css::ToString(css::ValueId::ScaleX));
        builder.Append(u8'(');
        Serialise(builder, context, style, function.Get<css::computed::ScaleFunction>().X);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::ScaleY:
        builder.Append(css::ToString(css::ValueId::ScaleY));
        builder.Append(u8'(');
        Serialise(builder, context, style, function.Get<css::computed::ScaleFunction>().Y);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::ScaleZ:
        builder.Append(css::ToString(css::ValueId::ScaleZ));
        builder.Append(u8'(');
        Serialise(builder, context, style, function.Get<css::computed::ScaleFunction>().Z);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::Scale:
      case css::computed::TransformFunctionType::Scale3D:
      {
        auto &scale = function.Get<css::computed::ScaleFunction>();
        if (!function.Is3DOperation())
        {
          if (scale.X == scale.Y)
          {
            builder.Append(css::ToString(css::ValueId::Scale));
            builder.Append(u8'(');
            Serialise(builder, context, style, scale.X);
            builder.Append(u8')');
            return;
          }
          builder.Append(css::ToString(css::ValueId::Scale));
          builder.Append(u8'(');
          Serialise(builder, context, style, scale.X);
          builder.Append(u8", ");
          Serialise(builder, context, style, scale.Y);
          builder.Append(u8')');
          return;
        }
        builder.Append(css::ToString(css::ValueId::Scale3d));
        builder.Append(u8'(');
        Serialise(builder, context, style, scale.X);
        builder.Append(u8", ");
        Serialise(builder, context, style, scale.Y);
        builder.Append(u8", ");
        Serialise(builder, context, style, scale.Z);
        builder.Append(u8')');
        return;
      }
      case css::computed::TransformFunctionType::RotateX:
        builder.Append(css::ToString(css::ValueId::RotateX));
        builder.Append(u8'(');
        Serialise(builder, context, style, function.Get<css::computed::RotateFunction>().Angle);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::RotateY:
        builder.Append(css::ToString(css::ValueId::RotateY));
        builder.Append(u8'(');
        Serialise(builder, context, style, function.Get<css::computed::RotateFunction>().Angle);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::RotateZ:
        builder.Append(css::ToString(css::ValueId::RotateZ));
        builder.Append(u8'(');
        Serialise(builder, context, style, function.Get<css::computed::RotateFunction>().Angle);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::Rotate:
        builder.Append(css::ToString(css::ValueId::Rotate));
        builder.Append(u8'(');
        Serialise(builder, context, style, function.Get<css::computed::RotateFunction>().Angle);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::Rotate3D:
      {
        auto &rotate = function.Get<css::computed::RotateFunction>();
        builder.Append(css::ToString(css::ValueId::Rotate3d));
        builder.Append(u8'(');
        Serialise(builder, context, style, rotate.X);
        builder.Append(u8", ");
        Serialise(builder, context, style, rotate.Y);
        builder.Append(u8", ");
        Serialise(builder, context, style, rotate.Z);
        builder.Append(u8", ");
        Serialise(builder, context, style, rotate.Angle);
        builder.Append(u8')');
        return;
      }
      case css::computed::TransformFunctionType::SkewX:
        builder.Append(css::ToString(css::ValueId::SkewX));
        builder.Append(u8'(');
        Serialise(builder, context, style, function.Get<css::computed::SkewFunction>().AngleX);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::SkewY:
        builder.Append(css::ToString(css::ValueId::SkewY));
        builder.Append(u8'(');
        Serialise(builder, context, style, function.Get<css::computed::SkewFunction>().AngleY);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::Skew:
      {
        auto &skew = function.Get<css::computed::SkewFunction>();
        if (skew.AngleY.IsZero())
        {
          builder.Append(css::ToString(css::ValueId::Skew));
          builder.Append(u8'(');
          Serialise(builder, context, style, skew.AngleX);
          builder.Append(u8')');
          return;
        }
        builder.Append(css::ToString(css::ValueId::Skew));
        builder.Append(u8'(');
        Serialise(builder, context, style, skew.AngleX);
        builder.Append(u8", ");
        Serialise(builder, context, style, skew.AngleY);
        builder.Append(u8')');
        return;
      }
      case css::computed::TransformFunctionType::Perspective:
        builder.Append(css::ToString(css::ValueId::Perspective));
        builder.Append(u8'(');
        Serialise(builder, context, style, function.Get<css::computed::PerspectiveFunction>().Distance);
        builder.Append(u8')');
        return;
      case css::computed::TransformFunctionType::Matrix:
      case css::computed::TransformFunctionType::Matrix3D:
      {
        TransformationMatrix transform;
        function.Apply(transform, {});
        Serialise(builder, context, style, transform);
        return;
      }
    }

    krys_unreachable();
  }

  namespace
  {
    template <size_t N>
    void SerialiseMatrix(StringBuilder &builder, const css::SerialisationContext &context, css::ValueId name,
                         const std::array<double, N> &values) noexcept
    {
      builder.Append(css::ToString(name));
      builder.Append(u8'(');
      for (size_t i = 0; i < N; ++i)
      {
        if (i)
        {
          builder.Append(u8", ");
        }
        css::Serialise(builder, context, css::NumberRaw<> {values[i]});
      }
      builder.Append(u8')');
    }
  }

  void Serialiser<TransformationMatrix>::operator()(StringBuilder &builder,
                                                    const css::SerialisationContext &context,
                                                    const RenderStyle &style,
                                                    const TransformationMatrix &transform) noexcept
  {
    auto zoom = style.UsedZoom();
    if (transform.IsAffine())
    {
      std::array values {transform.A(), transform.B(),        transform.C(),
                         transform.D(), transform.E() / zoom, transform.F() / zoom};
      SerialiseMatrix(builder, context, css::ValueId::Matrix, values);
      return;
    }

    std::array values {
      transform.M11(),        transform.M12(),        transform.M13(),        transform.M14() * zoom,
      transform.M21(),        transform.M22(),        transform.M23(),        transform.M24() * zoom,
      transform.M31(),        transform.M32(),        transform.M33(),        transform.M34() * zoom,
      transform.M41() / zoom, transform.M42() / zoom, transform.M43() / zoom, transform.M44()};
    SerialiseMatrix(builder, context, css::ValueId::Matrix3d, values);
  }

  // MARK: - Blending
  css::computed::TransformFunction
    Blending<css::computed::TransformFunction>::Blend(const css::computed::TransformFunction &from,
                                                      const css::computed::TransformFunction &to,
                                                      const BlendingContext &context) noexcept
  {
    return BlendTransformFunctions(&from, to, context);
  }

  // MARK: - Platform
  TransformOperation
    ToPlatform<css::computed::TransformFunction>::operator()(const css::computed::TransformFunction &value,
                                                             const SizeF &size) noexcept
  {
    return value.ToPlatform(size);
  }
}
