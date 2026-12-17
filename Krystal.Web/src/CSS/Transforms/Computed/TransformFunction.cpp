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

#include "Krystal.Web/CSS/Transforms/Computed/TransformFunction.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"

namespace krys::web::css
{
  TransformOperation
    ToPlatform<computed::TransformFunction>::operator()(const computed::TransformFunction &value,
                                                        const SizeF &size, ZoomFactor zoom) noexcept
  {
    return value.ToPlatform(size, zoom);
  }
}

namespace krys::web::css
{
  namespace
  {
    /// @brief @p value in pixels or as a percentage.
    // FIXME: This should use `ToComputed`, but that clamps lengths between `MinValueForCssLength` and
    // `MaxValueForCssLength`, which breaks translating content off to infinity and back.
    KRYS_NODISCARD computed::TranslateLengthPercentage
      ToTranslateLengthPercentage(const specified::LengthPercentage<> &value,
                                  const ComputationContext &context) noexcept
    {
      using Result = computed::TranslateLengthPercentage;
      if (auto literal = value.GetLiteral())
      {
        return SwitchOnUnitType(
          literal->Unit, [&](PercentageUnit) -> Result
          { return typename Result::Percentage {static_cast<float>(literal->Value)}; },
          [&](LengthUnit unit) -> Result
          {
            return typename Result::Fixed {static_cast<float>(
              css::CanonicalizeLength(literal->Value, unit, context.ToLengthConversionData()))};
          });
      }
      return Result {ToComputed(value, context)};
    }

    KRYS_NODISCARD computed::Length<> ToTranslateLength(const specified::Length<> &value,
                                                        const ComputationContext &context) noexcept
    {
      if (auto literal = value.GetLiteral())
      {
        return computed::Length<> {static_cast<float>(
          css::CanonicalizeLength(literal->Value, literal->Unit, context.ToLengthConversionData()))};
      }
      return ToComputed(value, context);
    }
  }

  namespace
  {
    /// @brief Appends `name(arguments)`.
    template <typename... Ts>
    void SerialiseTransformFunction(StringBuilder &builder, const ComputedStyle &style, KeywordId name,
                                    const Ts &...arguments) noexcept
    {
      builder.Append(ToString(name));
      builder.Append(u8'(');
      SerialiseOnTupleLike(builder, std::tie(arguments...), u8", ", style);
      builder.Append(u8')');
    }
  }
}

namespace krys::web::css::traits
{
  computed::TransformFunction
    ToComputed<computed::TransformFunction>::operator()(const specified::TransformFunction &value,
                                                        const ComputationContext &context) noexcept
  {
    using Type = computed::TransformFunctionType;
    using Function = computed::TransformFunction;

    auto toComputed = [&](const auto &argument)
    {
      return css::ToComputed(argument, context);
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
      return Function(computed::RotateFunction {x, y, z, toComputed(angle)}, type);
    };
    auto numbers = [&](const auto &arguments)
    {
      std::array<double, PartCount<remove_cvref_t<decltype(*arguments)>>> result;
      std::ranges::transform(*arguments, result.begin(),
                             [&](const auto &argument) { return toComputed(argument).Value; });
      return result;
    };

    return krys::SwitchOn(
      value,
      [&](const specified::MatrixFunction &matrix)
      {
        auto e = numbers(matrix.Parameters);
        return Function(computed::MatrixFunction {e[0], e[1], e[2], e[3], e[4], e[5]});
      },
      [&](const specified::Matrix3DFunction &matrix)
      {
        auto e = numbers(matrix.Parameters);
        TransformationMatrix result(e[0], e[1], e[2], e[3], e[4], e[5], e[6], e[7], e[8], e[9], e[10], e[11],
                                    e[12], e[13], e[14], e[15]);
        return Function(computed::Matrix3DFunction(result));
      },
      [&](const specified::TranslateFunction &translate)
      {
        const auto &y = GetPart<1>(translate.Parameters);
        return translation(ToTranslateLengthPercentage(GetPart<0>(translate.Parameters), context),
                           y ? ToTranslateLengthPercentage(*y, context)
                             : computed::TranslateLengthPercentage {0_css_px},
                           0_css_px, Type::Translate);
      },
      [&](const specified::Translate3DFunction &translate)
      {
        return translation(ToTranslateLengthPercentage(GetPart<0>(translate.Parameters), context),
                           ToTranslateLengthPercentage(GetPart<1>(translate.Parameters), context),
                           ToTranslateLength(GetPart<2>(translate.Parameters), context), Type::Translate3D);
      },
      [&](const specified::TranslateXFunction &translate)
      {
        return translation(ToTranslateLengthPercentage(translate.Parameters, context), 0_css_px, 0_css_px,
                           Type::TranslateX);
      },
      [&](const specified::TranslateYFunction &translate)
      {
        return translation(0_css_px, ToTranslateLengthPercentage(translate.Parameters, context), 0_css_px,
                           Type::TranslateY);
      },
      [&](const specified::TranslateZFunction &translate)
      {
        return translation(0_css_px, 0_css_px, ToTranslateLength(translate.Parameters, context),
                           Type::TranslateZ);
      },
      [&](const specified::ScaleFunction &scale)
      {
        auto x = toComputed(GetPart<0>(scale.Parameters));
        const auto &y = GetPart<1>(scale.Parameters);
        return scaling(x, y ? toComputed(*y) : x, 1_css_number, Type::Scale);
      },
      [&](const specified::Scale3DFunction &scale)
      {
        return scaling(toComputed(GetPart<0>(scale.Parameters)), toComputed(GetPart<1>(scale.Parameters)),
                       toComputed(GetPart<2>(scale.Parameters)), Type::Scale3D);
      },
      [&](const specified::ScaleXFunction &scale)
      { return scaling(toComputed(scale.Parameters), 1_css_number, 1_css_number, Type::ScaleX); },
      [&](const specified::ScaleYFunction &scale)
      { return scaling(1_css_number, toComputed(scale.Parameters), 1_css_number, Type::ScaleY); },
      [&](const specified::ScaleZFunction &scale)
      { return scaling(1_css_number, 1_css_number, toComputed(scale.Parameters), Type::ScaleZ); },
      [&](const specified::RotateFunction &rotate)
      { return rotation(0_css_number, 0_css_number, 1_css_number, rotate.Parameters, Type::Rotate); },
      [&](const specified::Rotate3DFunction &rotate)
      {
        return rotation(toComputed(GetPart<0>(rotate.Parameters)), toComputed(GetPart<1>(rotate.Parameters)),
                        toComputed(GetPart<2>(rotate.Parameters)), GetPart<3>(rotate.Parameters),
                        Type::Rotate3D);
      },
      [&](const specified::RotateXFunction &rotate)
      { return rotation(1_css_number, 0_css_number, 0_css_number, rotate.Parameters, Type::RotateX); },
      [&](const specified::RotateYFunction &rotate)
      { return rotation(0_css_number, 1_css_number, 0_css_number, rotate.Parameters, Type::RotateY); },
      [&](const specified::RotateZFunction &rotate)
      { return rotation(0_css_number, 0_css_number, 1_css_number, rotate.Parameters, Type::RotateZ); },
      [&](const specified::SkewFunction &skew)
      {
        const auto &y = GetPart<1>(skew.Parameters);
        return Function(computed::SkewFunction {toComputed(GetPart<0>(skew.Parameters)),
                                                y ? toComputed(*y) : computed::Angle<> {0_css_deg}},
                        Type::Skew);
      },
      [&](const specified::SkewXFunction &skew)
      { return Function(computed::SkewFunction {toComputed(skew.Parameters), 0_css_deg}, Type::SkewX); },
      [&](const specified::SkewYFunction &skew)
      { return Function(computed::SkewFunction {0_css_deg, toComputed(skew.Parameters)}, Type::SkewY); },
      [&](const specified::PerspectiveFunction &perspective)
      {
        return krys::SwitchOn(
          perspective.Parameters,
          [](keywords::None none) { return Function(computed::PerspectiveFunction {none}); },
          [&](const specified::Length<NonNegative> &length)
          { return Function(computed::PerspectiveFunction {toComputed(length)}); });
      });
  }

  void Serialise<computed::TransformFunction>::operator()(StringBuilder &builder,
                                                          const computed::TransformFunction &value,
                                                          const ComputedStyle &style) noexcept
  {
    using Type = computed::TransformFunctionType;

    auto append = [&](KeywordId name, const auto &...arguments)
    {
      SerialiseTransformFunction(builder, style, name, arguments...);
    };
    // A zero percentage is a zero length.
    auto toLength = [](const computed::TranslateLengthPercentage &length) -> computed::LengthPercentage<>
    {
      return length.IsKnownZero() ? computed::LengthPercentage<> {0_css_px} : length;
    };

    switch (value.GetType())
    {
      case Type::TranslateX:
        append(KeywordId::TranslateX, toLength(value.Get<computed::TranslateFunction>().X));
        return;
      case Type::TranslateY:
        append(KeywordId::TranslateY, toLength(value.Get<computed::TranslateFunction>().Y));
        return;
      case Type::TranslateZ:
        append(KeywordId::TranslateZ, value.Get<computed::TranslateFunction>().Z);
        return;
      case Type::Translate:
      case Type::Translate3D:
      {
        const auto &translate = value.Get<computed::TranslateFunction>();
        if (value.Is3DOperation())
        {
          append(KeywordId::Translate3d, toLength(translate.X), toLength(translate.Y), translate.Z);
        }
        else if (!translate.Y.IsKnownZero() || translate.Y.IsPercent())
        {
          append(KeywordId::Translate, toLength(translate.X), toLength(translate.Y));
        }
        else
        {
          append(KeywordId::Translate, toLength(translate.X));
        }
        return;
      }
      case Type::ScaleX: append(KeywordId::ScaleX, value.Get<computed::ScaleFunction>().X); return;
      case Type::ScaleY: append(KeywordId::ScaleY, value.Get<computed::ScaleFunction>().Y); return;
      case Type::ScaleZ: append(KeywordId::ScaleZ, value.Get<computed::ScaleFunction>().Z); return;
      case Type::Scale:
      case Type::Scale3D:
      {
        const auto &scale = value.Get<computed::ScaleFunction>();
        if (value.Is3DOperation())
        {
          append(KeywordId::Scale3d, scale.X, scale.Y, scale.Z);
        }
        else if (scale.X != scale.Y)
        {
          append(KeywordId::Scale, scale.X, scale.Y);
        }
        else
        {
          append(KeywordId::Scale, scale.X);
        }
        return;
      }
      case Type::RotateX: append(KeywordId::RotateX, value.Get<computed::RotateFunction>().Angle); return;
      case Type::RotateY: append(KeywordId::RotateY, value.Get<computed::RotateFunction>().Angle); return;
      case Type::RotateZ: append(KeywordId::RotateZ, value.Get<computed::RotateFunction>().Angle); return;
      case Type::Rotate:  append(KeywordId::Rotate, value.Get<computed::RotateFunction>().Angle); return;
      case Type::Rotate3D:
      {
        const auto &rotate = value.Get<computed::RotateFunction>();
        append(KeywordId::Rotate3d, rotate.X, rotate.Y, rotate.Z, rotate.Angle);
        return;
      }
      case Type::SkewX: append(KeywordId::SkewX, value.Get<computed::SkewFunction>().AngleX); return;
      case Type::SkewY: append(KeywordId::SkewY, value.Get<computed::SkewFunction>().AngleY); return;
      case Type::Skew:
      {
        const auto &skew = value.Get<computed::SkewFunction>();
        if (skew.AngleY.IsZero())
        {
          append(KeywordId::Skew, skew.AngleX);
        }
        else
        {
          append(KeywordId::Skew, skew.AngleX, skew.AngleY);
        }
        return;
      }
      case Type::Perspective:
        append(KeywordId::Perspective, value.Get<computed::PerspectiveFunction>().Distance);
        return;
      case Type::Matrix:
      case Type::Matrix3D:
      {
        // The matrix serialises at the zoom it's used at, which is taken out again.
        TransformationMatrix transform;
        value.Apply(transform, {}, style.UsedZoomForLength());
        css::Serialise(builder, transform, style);
        return;
      }
    }

    krys_unreachable();
  }

  void Serialise<TransformationMatrix>::operator()(StringBuilder &builder,
                                                   const TransformationMatrix &transform,
                                                   const krys::web::css::ComputedStyle &style) noexcept
  {
    auto append = [&](KeywordId name, auto... numbers)
    {
      SerialiseTransformFunction(builder, style, name, computed::Number<> {numbers}...);
    };
    // The matrix is at the style's used zoom, and its serialisation isn't.
    const double zoom = style.UsedZoomForLength().Value;
    if (transform.IsAffine())
    {
      append(KeywordId::Matrix, transform.A(), transform.B(), transform.C(), transform.D(),
             transform.E() / zoom, transform.F() / zoom);
      return;
    }
    append(KeywordId::Matrix3d, transform.M11(), transform.M12(), transform.M13(), transform.M14() * zoom,
           transform.M21(), transform.M22(), transform.M23(), transform.M24() * zoom, transform.M31(),
           transform.M32(), transform.M33(), transform.M34() * zoom, transform.M41() / zoom,
           transform.M42() / zoom, transform.M43() / zoom, transform.M44());
  }

  computed::TransformFunction
    Blend<computed::TransformFunction>::operator()(const computed::TransformFunction &from,
                                                   const computed::TransformFunction &to,
                                                   const BlendingContext &context) noexcept
  {
    return css::BlendTransformFunctions(&from, to, context);
  }
}
