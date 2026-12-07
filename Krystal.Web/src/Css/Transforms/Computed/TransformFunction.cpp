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

#include "Krystal.Web/Css/Transforms/Computed/TransformFunction.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperSpecifiedConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::style
{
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

  css::computed::TransformFunction
    Blending<css::computed::TransformFunction>::Blend(const css::computed::TransformFunction &from,
                                                      const css::computed::TransformFunction &to,
                                                      const BlendingContext &context) noexcept
  {
    return BlendTransformFunctions(&from, to, context);
  }

  TransformOperation
    ToPlatform<css::computed::TransformFunction>::operator()(const css::computed::TransformFunction &value,
                                                             const SizeF &size) noexcept
  {
    return value.ToPlatform(size);
  }
}

namespace krys::web::css
{
  namespace
  {
    /// @brief Appends `name(arguments)`.
    template <typename... Ts>
    void SerialiseTransformFunction(StringBuilder &builder, const RenderStyle &style, ValueId name,
                                    const Ts &...arguments) noexcept
    {
      builder.Append(ToString(name));
      builder.Append(u8'(');
      SerialiseOnTupleLike(builder, std::tie(arguments...), u8", ", style);
      builder.Append(u8')');
    }
  }

  void Serialiser<computed::TransformFunction>::operator()(StringBuilder &builder,
                                                           const computed::TransformFunction &value,
                                                           const RenderStyle &style) noexcept
  {
    using Type = computed::TransformFunctionType;

    auto append = [&](ValueId name, const auto &...arguments)
    {
      SerialiseTransformFunction(builder, style, name, arguments...);
    };
    // A zero percentage is a zero length.
    auto toLength = [](const computed::TranslateLengthPercentage &length) -> computed::LengthPercentage<>
    {
      return length.IsKnownZero() ? computed::LengthPercentage<> {0_css_px} : *length.TrySpecified();
    };

    switch (value.GetType())
    {
      case Type::TranslateX:
        append(ValueId::TranslateX, toLength(value.Get<computed::TranslateFunction>().X));
        return;
      case Type::TranslateY:
        append(ValueId::TranslateY, toLength(value.Get<computed::TranslateFunction>().Y));
        return;
      case Type::TranslateZ: append(ValueId::TranslateZ, value.Get<computed::TranslateFunction>().Z); return;
      case Type::Translate:
      case Type::Translate3D:
      {
        const auto &translate = value.Get<computed::TranslateFunction>();
        if (value.Is3DOperation())
        {
          append(ValueId::Translate3d, toLength(translate.X), toLength(translate.Y), translate.Z);
        }
        else if (!translate.Y.IsKnownZero() || translate.Y.IsPercent())
        {
          append(ValueId::Translate, toLength(translate.X), toLength(translate.Y));
        }
        else
        {
          append(ValueId::Translate, toLength(translate.X));
        }
        return;
      }
      case Type::ScaleX: append(ValueId::ScaleX, value.Get<computed::ScaleFunction>().X); return;
      case Type::ScaleY: append(ValueId::ScaleY, value.Get<computed::ScaleFunction>().Y); return;
      case Type::ScaleZ: append(ValueId::ScaleZ, value.Get<computed::ScaleFunction>().Z); return;
      case Type::Scale:
      case Type::Scale3D:
      {
        const auto &scale = value.Get<computed::ScaleFunction>();
        if (value.Is3DOperation())
        {
          append(ValueId::Scale3d, scale.X, scale.Y, scale.Z);
        }
        else if (scale.X != scale.Y)
        {
          append(ValueId::Scale, scale.X, scale.Y);
        }
        else
        {
          append(ValueId::Scale, scale.X);
        }
        return;
      }
      case Type::RotateX: append(ValueId::RotateX, value.Get<computed::RotateFunction>().Angle); return;
      case Type::RotateY: append(ValueId::RotateY, value.Get<computed::RotateFunction>().Angle); return;
      case Type::RotateZ: append(ValueId::RotateZ, value.Get<computed::RotateFunction>().Angle); return;
      case Type::Rotate:  append(ValueId::Rotate, value.Get<computed::RotateFunction>().Angle); return;
      case Type::Rotate3D:
      {
        const auto &rotate = value.Get<computed::RotateFunction>();
        append(ValueId::Rotate3d, rotate.X, rotate.Y, rotate.Z, rotate.Angle);
        return;
      }
      case Type::SkewX: append(ValueId::SkewX, value.Get<computed::SkewFunction>().AngleX); return;
      case Type::SkewY: append(ValueId::SkewY, value.Get<computed::SkewFunction>().AngleY); return;
      case Type::Skew:
      {
        const auto &skew = value.Get<computed::SkewFunction>();
        if (skew.AngleY.IsZero())
        {
          append(ValueId::Skew, skew.AngleX);
        }
        else
        {
          append(ValueId::Skew, skew.AngleX, skew.AngleY);
        }
        return;
      }
      case Type::Perspective:
        append(ValueId::Perspective, value.Get<computed::PerspectiveFunction>().Distance);
        return;
      case Type::Matrix:
      case Type::Matrix3D:
      {
        TransformationMatrix transform;
        value.Apply(transform, {});
        Serialise(builder, transform, style);
        return;
      }
    }

    krys_unreachable();
  }

  void Serialiser<TransformationMatrix>::operator()(StringBuilder &builder,
                                                    const TransformationMatrix &transform,
                                                    const RenderStyle &style) noexcept
  {
    auto append = [&](ValueId name, auto... numbers)
    {
      SerialiseTransformFunction(builder, style, name, computed::Number<> {numbers}...);
    };
    const double zoom = style.UsedZoom();
    if (transform.IsAffine())
    {
      append(ValueId::Matrix, transform.A(), transform.B(), transform.C(), transform.D(),
             transform.E() / zoom, transform.F() / zoom);
      return;
    }
    append(ValueId::Matrix3d, transform.M11(), transform.M12(), transform.M13(), transform.M14() * zoom,
           transform.M21(), transform.M22(), transform.M23(), transform.M24() * zoom, transform.M31(),
           transform.M32(), transform.M33(), transform.M34() * zoom, transform.M41() / zoom,
           transform.M42() / zoom, transform.M43() / zoom, transform.M44());
  }
}
