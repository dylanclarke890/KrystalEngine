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
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  namespace
  {
    /// @brief @p value in pixels or as a percentage.
    // FIXME: This should use `ConvertToStyle`, but that clamps lengths between `MinValueForCssLength` and
    // `MaxValueForCssLength`, which breaks translating content off to infinity and back.
    KRYS_NODISCARD css::computed::TranslateLengthPercentage
      ToTranslateLengthPercentage(const css::specified::LengthPercentage<> &value,
                                  const BuilderState &state) noexcept
    {
      using Result = css::computed::TranslateLengthPercentage;
      if (auto raw = value.GetRaw())
      {
        return css::SwitchOnUnitType(
          raw->Unit, [&](css::PercentageUnit) -> Result
          { return typename Result::Percentage {static_cast<float>(raw->Value)}; },
          [&](css::LengthUnit unit) -> Result
          {
            return typename Result::Fixed {
              static_cast<float>(CanonicalizeLength(raw->Value, unit, state.CssToLengthConversionData()))};
          });
      }
      return Result {ConvertToStyle(value, state)};
    }

    KRYS_NODISCARD css::computed::Length<> ToTranslateLength(const css::specified::Length<> &value,
                                                             const BuilderState &state) noexcept
    {
      if (auto raw = value.GetRaw())
      {
        return css::computed::Length<> {
          static_cast<float>(CanonicalizeLength(raw->Value, raw->Unit, state.CssToLengthConversionData()))};
      }
      return ConvertToStyle(value, state);
    }
  }

  css::computed::TransformFunction
    ToStyle<css::specified::TransformFunction>::operator()(const css::specified::TransformFunction &value,
                                                           const BuilderState &state) noexcept
  {
    namespace specified = css::specified;
    namespace computed = css::computed;
    using Type = computed::TransformFunctionType;
    using Function = computed::TransformFunction;

    auto toStyle = [&](const auto &argument)
    {
      return ConvertToStyle(argument, state);
    };
    auto translation = [](computed::TranslateLengthPercentage x, computed::TranslateLengthPercentage y,
                          computed::Length<> z, Type type)
    {
      return Function(computed::TranslateFunction {krys::move(x), krys::move(y), krys::move(z)}, type);
    };
    auto scaling = [](computed::NumberOrPercentageResolvedToNumber<> x,
                      computed::NumberOrPercentageResolvedToNumber<> y,
                      computed::NumberOrPercentageResolvedToNumber<> z, Type type)
    {
      return Function(computed::ScaleFunction {x, y, z}, type);
    };
    auto rotation = [&](computed::Number<> x, computed::Number<> y, computed::Number<> z,
                        const specified::Angle<> &angle, Type type)
    {
      return Function(computed::RotateFunction {x, y, z, toStyle(angle)}, type);
    };
    auto numbers = [&](const auto &arguments)
    {
      std::array<double, std::tuple_size_v<remove_cvref_t<decltype(arguments.Value)>>> result;
      std::ranges::transform(arguments.Value, result.begin(),
                             [&](const auto &argument) { return toStyle(argument).Value; });
      return result;
    };

    return krys::SwitchOn(
      value,
      [&](const specified::MatrixFunction &matrix)
      {
        auto zoom = state.CssToLengthConversionData().Zoom();
        auto e = numbers(matrix.Parameters);
        return Function(computed::MatrixFunction {e[0], e[1], e[2], e[3], e[4] * zoom, e[5] * zoom});
      },
      [&](const specified::Matrix3DFunction &matrix)
      {
        auto e = numbers(matrix.Parameters);
        TransformationMatrix result(e[0], e[1], e[2], e[3], e[4], e[5], e[6], e[7], e[8], e[9], e[10], e[11],
                                    e[12], e[13], e[14], e[15]);
        result.Zoom(state.CssToLengthConversionData().Zoom());
        return Function(computed::Matrix3DFunction(result));
      },
      [&](const specified::TranslateFunction &translate)
      {
        const auto &y = get<1>(translate.Parameters);
        return translation(ToTranslateLengthPercentage(get<0>(translate.Parameters), state),
                           y ? ToTranslateLengthPercentage(*y, state)
                             : computed::TranslateLengthPercentage {0_css_px},
                           0_css_px, Type::Translate);
      },
      [&](const specified::Translate3DFunction &translate)
      {
        return translation(ToTranslateLengthPercentage(get<0>(translate.Parameters), state),
                           ToTranslateLengthPercentage(get<1>(translate.Parameters), state),
                           ToTranslateLength(get<2>(translate.Parameters), state), Type::Translate3D);
      },
      [&](const specified::TranslateXFunction &translate)
      {
        return translation(ToTranslateLengthPercentage(translate.Parameters, state), 0_css_px, 0_css_px,
                           Type::TranslateX);
      },
      [&](const specified::TranslateYFunction &translate)
      {
        return translation(0_css_px, ToTranslateLengthPercentage(translate.Parameters, state), 0_css_px,
                           Type::TranslateY);
      },
      [&](const specified::TranslateZFunction &translate)
      {
        return translation(0_css_px, 0_css_px, ToTranslateLength(translate.Parameters, state),
                           Type::TranslateZ);
      },
      [&](const specified::ScaleFunction &scale)
      {
        auto x = toStyle(get<0>(scale.Parameters));
        const auto &y = get<1>(scale.Parameters);
        return scaling(x, y ? toStyle(*y) : x, 1_css_number, Type::Scale);
      },
      [&](const specified::Scale3DFunction &scale)
      {
        return scaling(toStyle(get<0>(scale.Parameters)), toStyle(get<1>(scale.Parameters)),
                       toStyle(get<2>(scale.Parameters)), Type::Scale3D);
      },
      [&](const specified::ScaleXFunction &scale)
      { return scaling(toStyle(scale.Parameters), 1_css_number, 1_css_number, Type::ScaleX); },
      [&](const specified::ScaleYFunction &scale)
      { return scaling(1_css_number, toStyle(scale.Parameters), 1_css_number, Type::ScaleY); },
      [&](const specified::ScaleZFunction &scale)
      { return scaling(1_css_number, 1_css_number, toStyle(scale.Parameters), Type::ScaleZ); },
      [&](const specified::RotateFunction &rotate)
      { return rotation(0_css_number, 0_css_number, 1_css_number, rotate.Parameters, Type::Rotate); },
      [&](const specified::Rotate3DFunction &rotate)
      {
        return rotation(toStyle(get<0>(rotate.Parameters)), toStyle(get<1>(rotate.Parameters)),
                        toStyle(get<2>(rotate.Parameters)), get<3>(rotate.Parameters), Type::Rotate3D);
      },
      [&](const specified::RotateXFunction &rotate)
      { return rotation(1_css_number, 0_css_number, 0_css_number, rotate.Parameters, Type::RotateX); },
      [&](const specified::RotateYFunction &rotate)
      { return rotation(0_css_number, 1_css_number, 0_css_number, rotate.Parameters, Type::RotateY); },
      [&](const specified::RotateZFunction &rotate)
      { return rotation(0_css_number, 0_css_number, 1_css_number, rotate.Parameters, Type::RotateZ); },
      [&](const specified::SkewFunction &skew)
      {
        const auto &y = get<1>(skew.Parameters);
        return Function(computed::SkewFunction {toStyle(get<0>(skew.Parameters)),
                                                y ? toStyle(*y) : computed::Angle<> {0_css_deg}},
                        Type::Skew);
      },
      [&](const specified::SkewXFunction &skew)
      { return Function(computed::SkewFunction {toStyle(skew.Parameters), 0_css_deg}, Type::SkewX); },
      [&](const specified::SkewYFunction &skew)
      { return Function(computed::SkewFunction {0_css_deg, toStyle(skew.Parameters)}, Type::SkewY); },
      [&](const specified::PerspectiveFunction &perspective)
      {
        return krys::SwitchOn(
          perspective.Parameters,
          [](css::keywords::None none) { return Function(computed::PerspectiveFunction {none}); },
          [&](const specified::Length<css::NonNegative> &length)
          { return Function(computed::PerspectiveFunction {toStyle(length)}); });
      });
  }

  css::specified::TransformFunction
    ToCSS<css::computed::TransformFunction>::operator()(const css::computed::TransformFunction &function,
                                                        const RenderStyle &style) noexcept
  {
    namespace specified = css::specified;
    namespace computed = css::computed;
    using Type = computed::TransformFunctionType;
    using Result = specified::TransformFunction;

    auto toCSS = [&](const auto &argument)
    {
      return ConvertToCSS(argument, style);
    };
    // A zero percentage is a zero length.
    auto toLength = [&](const computed::TranslateLengthPercentage &length) -> specified::LengthPercentage<>
    {
      return length.IsKnownZero() ? specified::LengthPercentage<> {0_css_px} : toCSS(*length.TrySpecified());
    };

    switch (function.GetType())
    {
      case Type::TranslateX:
        return specified::TranslateXFunction {toLength(function.Get<computed::TranslateFunction>().X)};
      case Type::TranslateY:
        return specified::TranslateYFunction {toLength(function.Get<computed::TranslateFunction>().Y)};
      case Type::TranslateZ:
        return specified::TranslateZFunction {toCSS(function.Get<computed::TranslateFunction>().Z)};
      case Type::Translate:
      case Type::Translate3D:
      {
        const auto &translate = function.Get<computed::TranslateFunction>();
        if (function.Is3DOperation())
        {
          return specified::Translate3DFunction {
            {toLength(translate.X), toLength(translate.Y), toCSS(translate.Z)}};
        }
        Maybe<specified::LengthPercentage<>> y;
        if (!translate.Y.IsKnownZero() || translate.Y.IsPercent())
        {
          y = toLength(translate.Y);
        }
        return specified::TranslateFunction {{toLength(translate.X), krys::move(y)}};
      }
      case Type::ScaleX: return specified::ScaleXFunction {toCSS(function.Get<computed::ScaleFunction>().X)};
      case Type::ScaleY: return specified::ScaleYFunction {toCSS(function.Get<computed::ScaleFunction>().Y)};
      case Type::ScaleZ: return specified::ScaleZFunction {toCSS(function.Get<computed::ScaleFunction>().Z)};
      case Type::Scale:
      case Type::Scale3D:
      {
        const auto &scale = function.Get<computed::ScaleFunction>();
        if (function.Is3DOperation())
        {
          return specified::Scale3DFunction {{toCSS(scale.X), toCSS(scale.Y), toCSS(scale.Z)}};
        }
        Maybe<specified::ScaleFactor> y;
        if (scale.X != scale.Y)
        {
          y = toCSS(scale.Y);
        }
        return specified::ScaleFunction {{toCSS(scale.X), krys::move(y)}};
      }
      case Type::RotateX:
        return specified::RotateXFunction {toCSS(function.Get<computed::RotateFunction>().Angle)};
      case Type::RotateY:
        return specified::RotateYFunction {toCSS(function.Get<computed::RotateFunction>().Angle)};
      case Type::RotateZ:
        return specified::RotateZFunction {toCSS(function.Get<computed::RotateFunction>().Angle)};
      case Type::Rotate:
        return specified::RotateFunction {toCSS(function.Get<computed::RotateFunction>().Angle)};
      case Type::Rotate3D:
      {
        const auto &rotate = function.Get<computed::RotateFunction>();
        return specified::Rotate3DFunction {
          {toCSS(rotate.X), toCSS(rotate.Y), toCSS(rotate.Z), toCSS(rotate.Angle)}};
      }
      case Type::SkewX:
        return specified::SkewXFunction {toCSS(function.Get<computed::SkewFunction>().AngleX)};
      case Type::SkewY:
        return specified::SkewYFunction {toCSS(function.Get<computed::SkewFunction>().AngleY)};
      case Type::Skew:
      {
        const auto &skew = function.Get<computed::SkewFunction>();
        Maybe<specified::Angle<>> y;
        if (!skew.AngleY.IsZero())
        {
          y = toCSS(skew.AngleY);
        }
        return specified::SkewFunction {{toCSS(skew.AngleX), krys::move(y)}};
      }
      case Type::Perspective:
        return krys::SwitchOn(
          function.Get<computed::PerspectiveFunction>().Distance,
          [](css::keywords::None none) -> Result { return specified::PerspectiveFunction {{none}}; },
          [&](const computed::Length<css::NonNegative> &length) -> Result
          { return specified::PerspectiveFunction {{toCSS(length)}}; });
      case Type::Matrix:
      case Type::Matrix3D:
      {
        TransformationMatrix transform;
        function.Apply(transform, {});
        return ConvertToCSS(transform, style);
      }
    }

    krys_unreachable();
  }

  css::specified::TransformFunction
    ToCSS<TransformationMatrix>::operator()(const TransformationMatrix &transform,
                                            const RenderStyle &style) noexcept
  {
    auto number = [](double value)
    {
      return css::specified::Number<> {css::specified::Number<>::Raw {value}};
    };
    auto zoom = style.UsedZoom();
    if (transform.IsAffine())
    {
      return css::specified::MatrixFunction {{number(transform.A()), number(transform.B()),
                                              number(transform.C()), number(transform.D()),
                                              number(transform.E() / zoom), number(transform.F() / zoom)}};
    }
    return css::specified::Matrix3DFunction {
      {number(transform.M11()), number(transform.M12()), number(transform.M13()),
       number(transform.M14() * zoom), number(transform.M21()), number(transform.M22()),
       number(transform.M23()), number(transform.M24() * zoom), number(transform.M31()),
       number(transform.M32()), number(transform.M33()), number(transform.M34() * zoom),
       number(transform.M41() / zoom), number(transform.M42() / zoom), number(transform.M43() / zoom),
       number(transform.M44())}};
  }

  Ref<css::Value> CSSValueCreation<css::computed::TransformFunction>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::TransformFunction &value) noexcept
  {
    return css::TypedValue<css::specified::TransformFunction>::Create(ConvertToCSS(value, style));
  }

  // MARK: - Serialization

  void Serialiser<css::computed::TransformFunction>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::TransformFunction &value) noexcept
  {
    css::Serialise(builder, context, ConvertToCSS(value, style));
  }

  void Serialiser<TransformationMatrix>::operator()(StringBuilder &builder,
                                                    const css::SerialisationContext &context,
                                                    const RenderStyle &style,
                                                    const TransformationMatrix &transform) noexcept
  {
    css::Serialise(builder, context, ConvertToCSS(transform, style));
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
