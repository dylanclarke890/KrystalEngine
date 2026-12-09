/*
 * Copyright (C) 2008-2021 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Images/Specified/Gradient.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Color/ColorInterpolationMethodParsing.hpp"
#include "Krystal.Web/Css/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <tuple>

namespace krys::web::css
{
  // MARK: - Gradient Color Stop
  namespace
  {
    template <typename C, typename P>
    void ColorStopSerialisationForCSS(StringBuilder &builder,
                                      const specified::GradientColorStop<C, P> &stop) noexcept
    {
      if (stop.Color && stop.Position)
      {
        Serialise(builder, *stop.Color);
        builder.Append(u8' ');
        Serialise(builder, *stop.Position);
      }
      else if (stop.Color)
      {
        Serialise(builder, *stop.Color);
      }
      else if (stop.Position)
      {
        Serialise(builder, *stop.Position);
      }
    }
  }

  // MARK: - Gradient Color Interpolation
  namespace
  {
    bool AppendColorInterpolationMethod(StringBuilder &builder,
                                        specified::GradientColorInterpolationMethod colorInterpolationMethod,
                                        bool needsLeadingSpace) noexcept
    {
      return krys::SwitchOn(
        colorInterpolationMethod.Method.ColourSpace,
        [&](const ColourInterpolationMethod::OKLab &)
        {
          if (colorInterpolationMethod.DefaultMethod
              != specified::GradientColorInterpolationMethod::Default::OKLab)
          {
            builder.Append(needsLeadingSpace ? u8" in oklab" : u8"in oklab");
            return true;
          }
          return false;
        },
        [&](const ColourInterpolationMethod::SRGB &)
        {
          if (colorInterpolationMethod.DefaultMethod
              != specified::GradientColorInterpolationMethod::Default::SRGB)
          {
            builder.Append(needsLeadingSpace ? u8" in srgb" : u8"in srgb");
            return true;
          }
          return false;
        },
        [&]<typename MethodColourSpace>(const MethodColourSpace &methodColorSpace)
        {
          builder.Append(needsLeadingSpace ? u8" in " : u8"in ");
          builder.Append(CssName(methodColorSpace.InterpolationColourSpace));
          if constexpr (hasHueInterpolationMethod<MethodColourSpace>)
          {
            SerialisationForCss(builder, methodColorSpace.HueInterpolationMethod);
          }
          return true;
        });
    }
  }
}

namespace krys::web::css::traits
{
  void Serialise<specified::GradientAngularColorStop>::operator()(
    StringBuilder &builder, const specified::GradientAngularColorStop &stop) noexcept
  {
    ColorStopSerialisationForCSS(builder, stop);
  }

  void Serialise<specified::GradientLinearColorStop>::operator()(
    StringBuilder &builder, const specified::GradientLinearColorStop &stop) noexcept
  {
    ColorStopSerialisationForCSS(builder, stop);
  }

  // MARK: - LinearGradient
  void Serialise<specified::LinearGradient>::operator()(StringBuilder &builder,
                                                        const specified::LinearGradient &gradient) noexcept
  {
    bool wroteSomething = false;

    krys::SwitchOn(
      gradient.GradientLine,
      [&](const css::specified::Angle<> &angle)
      {
        krys::SwitchOn(
          angle,
          [&](const css::specified::Angle<>::Literal &angle)
          {
            if (ConvertToValueInUnitsOf<AngleUnit::Deg>(angle) == 180)
            {
              return;
            }

            css::Serialise(builder, angle);
            wroteSomething = true;
          },
          [&](const css::specified::Angle<>::Calc &angleCalc)
          {
            css::Serialise(builder, angleCalc);
            wroteSomething = true;
          });
      },
      [&](const specified::HorizontalSide &horizontal)
      {
        builder.Append(u8"to ");
        css::Serialise(builder, horizontal);
        wroteSomething = true;
      },
      [&](const specified::VerticalSide &vertical)
      {
        if (std::holds_alternative<keywords::Bottom>(vertical))
        {
          return;
        }

        builder.Append(u8"to ");
        css::Serialise(builder, vertical);
        wroteSomething = true;
      },
      [&](const SpaceSeparated<std::tuple<specified::HorizontalSide, specified::VerticalSide>> &pair)
      {
        builder.Append(u8"to ");
        css::Serialise(builder, pair);
        wroteSomething = true;
      });

    if (AppendColorInterpolationMethod(builder, gradient.ColourInterpolationMethod, wroteSomething))
    {
      wroteSomething = true;
    }

    if (wroteSomething)
    {
      builder.Append(u8", ");
    }

    css::Serialise(builder, gradient.Stops);
  }

  // MARK: - RadialGradient
  void Serialise<specified::RadialGradient::Ellipse>::operator()(
    StringBuilder &builder, const specified::RadialGradient::Ellipse &ellipse) noexcept
  {
    auto lengthBefore = builder.Length();

    krys::SwitchOn(
      ellipse.Size,
      [&](const specified::RadialGradient::Ellipse::SizeType &size) { css::Serialise(builder, size); },
      [&](const specified::RadialGradient::Extent &extent)
      {
        if (!std::holds_alternative<keywords::FarthestCorner>(extent))
        {
          css::Serialise(builder, extent);
        }
      });

    if (ellipse.Position)
    {
      if (!IsCenterPosition(*ellipse.Position))
      {
        bool wroteSomething = builder.Length() != lengthBefore;
        if (wroteSomething)
        {
          builder.Append(u8' ');
        }

        builder.Append(u8"at ");
        css::Serialise(builder, *ellipse.Position);
      }
    }
  }

  void Serialise<specified::RadialGradient::Circle>::operator()(
    StringBuilder &builder, const specified::RadialGradient::Circle &circle) noexcept
  {
    krys::SwitchOn(
      circle.Size,
      [&](const specified::RadialGradient::Circle::Length &length) { css::Serialise(builder, length); },
      [&](const specified::RadialGradient::Extent &extent)
      {
        if (!std::holds_alternative<keywords::FarthestCorner>(extent))
        {
          builder.Append(u8"circle ");
          css::Serialise(builder, extent);
        }
        else
        {
          builder.Append(u8"circle");
        }
      });

    if (circle.Position)
    {
      if (!IsCenterPosition(*circle.Position))
      {
        builder.Append(u8" at ");
        css::Serialise(builder, *circle.Position);
      }
    }
  }

  void Serialise<specified::RadialGradient>::operator()(StringBuilder &builder,
                                                        const specified::RadialGradient &gradient) noexcept
  {
    auto lengthBefore = builder.Length();
    css::Serialise(builder, gradient.GradientBox);
    bool wroteSomething = builder.Length() != lengthBefore;

    if (AppendColorInterpolationMethod(builder, gradient.ColourInterpolationMethod, wroteSomething))
    {
      wroteSomething = true;
    }

    if (wroteSomething)
    {
      builder.Append(u8", ");
    }

    css::Serialise(builder, gradient.Stops);
  }

  // MARK: - ConicGradient
  void Serialise<specified::ConicGradient::GradientBoxType>::operator()(
    StringBuilder &builder, const specified::ConicGradient::GradientBoxType &gradientBox) noexcept
  {
    bool wroteSomething = false;

    if (gradientBox.Angle)
    {
      krys::SwitchOn(
        *gradientBox.Angle,
        [&](const css::specified::Angle<>::Literal &angle)
        {
          if (angle.Value)
          {
            builder.Append(u8"from ");
            css::Serialise(builder, angle);
            wroteSomething = true;
          }
        },
        [&](const css::specified::Angle<>::Calc &angleCalc)
        {
          builder.Append(u8"from ");
          css::Serialise(builder, angleCalc);
          wroteSomething = true;
        });
    }

    if (gradientBox.Position && !IsCenterPosition(*gradientBox.Position))
    {
      if (wroteSomething)
      {
        builder.Append(u8' ');
      }
      builder.Append(u8"at ");
      css::Serialise(builder, *gradientBox.Position);
    }
  }

  void Serialise<specified::ConicGradient>::operator()(StringBuilder &builder,
                                                       const specified::ConicGradient &gradient) noexcept
  {
    auto lengthBefore = builder.Length();
    css::Serialise(builder, gradient.GradientBox);
    bool wroteSomething = builder.Length() != lengthBefore;

    if (AppendColorInterpolationMethod(builder, gradient.ColourInterpolationMethod, wroteSomething))
    {
      wroteSomething = true;
    }

    if (wroteSomething)
    {
      builder.Append(u8", ");
    }

    css::Serialise(builder, gradient.Stops);
  }
}

namespace krys::web::css::parse_property
{
  template <typename TStop, typename TConsumer>
  KRYS_NODISCARD static Maybe<css::specified::GradientColorStopList<TStop>>
    ConsumeColorStopList(TokenRange &tokens, PropertyParserState &state,
                         TConsumer consumeStopPosition) noexcept
  {
    typename css::specified::GradientColorStopList<TStop>::Container stops;

    // The first color stop cannot be a color hint.
    bool previousStopWasColorHint = true;
    do
    {
      TStop stop {Parse<css::specified::Color>(tokens, state), consumeStopPosition(tokens)};
      if (!stop.Color && !stop.Position)
      {
        return null;
      }

      // Two color hints in a row are not allowed.
      if (!stop.Color && previousStopWasColorHint)
      {
        return null;
      }
      previousStopWasColorHint = !stop.Color;

      // Stops with both a color and a position can have a second position, which shares the same color.
      if (stop.Color && stop.Position)
      {
        if (auto secondPosition = consumeStopPosition(tokens))
        {
          stops.push_back(stop);
          stop.Position = krys::move(secondPosition);
        }
      }
      stops.push_back(krys::move(stop));
    } while (ConsumeComma(tokens));

    // The last color stop cannot be a color hint.
    if (previousStopWasColorHint)
    {
      return null;
    }

    // Must have at least one stop to be valid.
    if (stops.empty())
    {
      return null;
    }

    return css::specified::GradientColorStopList<TStop> {krys::move(stops)};
  }

  KRYS_NODISCARD static Maybe<css::specified::GradientLinearColorStopList>
    ConsumeLinearColorStopList(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeColorStopList<css::specified::GradientLinearColorStop>(
      tokens, state,
      [&](TokenRange &tokens) { return Parse<css::specified::LengthPercentage<>>(tokens, state); });
  }

  KRYS_NODISCARD static Maybe<css::specified::GradientAngularColorStopList>
    ConsumeAngularColorStopList(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // NOTE: Angular color stops accept unitless zero values.
    // https://drafts.csswg.org/css-images-4/#typedef-color-stop-angle

    return ConsumeColorStopList<css::specified::GradientAngularColorStop>(
      tokens, state, [&](TokenRange &tokens)
      { return Parse<css::specified::AnglePercentage<>>(tokens, state, {.AllowUnitlessZeroAngle = true}); });
  }

  KRYS_NODISCARD static bool StopColorIs8Bit(const css::specified::Color &color) noexcept
  {
    return color.IsKeyword() || color.GetAbsoluteColor().TryGetAsSRGBABytes();
  }

  KRYS_NODISCARD static bool StopColorIs8Bit(const Markable<css::specified::Color> &color) noexcept
  {
    return !color || StopColorIs8Bit(*color);
  }

  template <typename TStop>
  KRYS_NODISCARD static css::specified::GradientColorInterpolationMethod
    ComputeGradientColorInterpolationMethod(
      Maybe<ColourInterpolationMethod> parsedColorInterpolationMethod,
      const css::specified::GradientColorStopList<TStop> &stops) noexcept
  {
    // We detect whether stops use legacy vs. non-legacy CSS color syntax using the following rules:
    //  - A ValueId is always considered legacy since all keyword based colors are considered legacy by the
    //    spec.
    //  - An actual Color value is considered legacy if it is stored as 8-bit sRGB.
    //
    // While this is accurate now, we should consider a more robust mechanism to detect this at parse
    // time, perhaps keeping this information in the Color itself.

    auto defaultColorInterpolationMethod = css::specified::GradientColorInterpolationMethod::Default::SRGB;
    for (auto &stop : stops)
    {
      if (StopColorIs8Bit(stop.Color))
      {
        continue;
      }

      defaultColorInterpolationMethod = css::specified::GradientColorInterpolationMethod::Default::OKLab;
      break;
    }

    if (parsedColorInterpolationMethod)
    {
      return {*parsedColorInterpolationMethod, defaultColorInterpolationMethod};
    }

    switch (defaultColorInterpolationMethod)
    {
      case css::specified::GradientColorInterpolationMethod::Default::SRGB:
      {
        return {{ColourInterpolationMethod::SRGB {}, AlphaPremultiplication::Premultiplied},
                defaultColorInterpolationMethod};
      }
      case css::specified::GradientColorInterpolationMethod::Default::OKLab:
      {
        return {{ColourInterpolationMethod::OKLab {}, AlphaPremultiplication::Premultiplied},
                defaultColorInterpolationMethod};
      }
    }

    krys_debug_assert(false);
    return {{ColourInterpolationMethod::SRGB {}, AlphaPremultiplication::Premultiplied},
            defaultColorInterpolationMethod};
  }

  enum class ShapeKeyword : bool
  {
    Circle,
    Ellipse,
  };

  KRYS_NODISCARD static Maybe<ShapeKeyword> ShapeKeywordFromValueId(ValueId id) noexcept
  {
    switch (id)
    {
      case ValueId::Circle:
      {
        return ShapeKeyword::Circle;
      }
      case ValueId::Ellipse:
      {
        return ShapeKeyword::Ellipse;
      }
      default:
      {
        return null;
      }
    }
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::LinearGradient>
    Parse<specified::LinearGradient>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                 const NumberParsingOptions &) noexcept
  {
    auto copy = tokens;
    // <side-or-corner> = [left | right] || [top | bottom]
    // linear-gradient() = linear-gradient(
    //   [ <angle> | to <side-or-corner> ]? || <color-interpolation-method>,
    //   <color-stop-list>
    // )

    using GradientLine = specified::LinearGradient::GradientLineType;

    auto consumeKeywordGradientLine = [&](TokenRange &tokens) -> Maybe<GradientLine>
    {
      Maybe<specified::HorizontalSide> horizontal;
      Maybe<specified::VerticalSide> vertical;
      if (!parse_property::ConsumeIdent<ValueId::To>(tokens)
          || !parse_property::ConsumeAnyOrder(tokens, state, horizontal, vertical))
      {
        return null;
      }
      if (horizontal && vertical)
      {
        return SpaceSeparated<std::tuple<specified::HorizontalSide, specified::VerticalSide>> {*horizontal,
                                                                                               *vertical};
      }
      return horizontal ? GradientLine {*horizontal} : GradientLine {*vertical};
    };

    Maybe<ColourInterpolationMethod> colorInterpolationMethod;

    if (copy.Peek().ValueId() == ValueId::In)
    {
      colorInterpolationMethod = parse_property::ConsumeColorInterpolationMethod(copy, state);
      if (!colorInterpolationMethod)
      {
        return null;
      }
    }

    Maybe<GradientLine> gradientLine;

    // NOTE: Linear gradient <angle> specifiers accept unitless zero values.
    // https://drafts.csswg.org/css-images-4/#typedef-linear-gradient-syntax

    if (auto angle = css::Parse<specified::Angle<>>(copy, state, {.AllowUnitlessZeroAngle = true}))
    {
      gradientLine = GradientLine {krys::move(*angle)};
    }
    else if (copy.Peek().ValueId() == ValueId::To)
    {
      auto keywordGradientLine = consumeKeywordGradientLine(copy);
      if (!keywordGradientLine)
      {
        return null;
      }
      gradientLine = krys::move(*keywordGradientLine);
    }

    if (gradientLine && !colorInterpolationMethod && copy.Peek().ValueId() == ValueId::In)
    {
      colorInterpolationMethod = parse_property::ConsumeColorInterpolationMethod(copy, state);
      if (!colorInterpolationMethod)
      {
        return null;
      }
    }

    if (gradientLine || colorInterpolationMethod)
    {
      if (!parse_property::ConsumeComma(copy))
      {
        return null;
      }
    }

    auto stops = parse_property::ConsumeLinearColorStopList(copy, state);
    if (!stops)
    {
      return null;
    }

    auto computedColorInterpolationMethod =
      parse_property::ComputeGradientColorInterpolationMethod(colorInterpolationMethod, *stops);

    tokens = copy;
    return specified::LinearGradient {
      .ColourInterpolationMethod = computedColorInterpolationMethod,
      .GradientLine = gradientLine.value_or(GradientLine {specified::VerticalSide {keywords::Bottom {}}}),
      .Stops = krys::move(*stops),
    };
  }

  Maybe<specified::RadialGradient>
    Parse<specified::RadialGradient>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                 const NumberParsingOptions &) noexcept
  {
    auto copy = tokens;
    // radial-gradient() = radial-gradient(
    //   [[ <ending-shape> || <size> ]? [ at <position> ]? ] || <color-interpolation-method>,
    //   <color-stop-list>
    // )

    const auto defaultExtent = specified::RadialGradient::Extent {keywords::FarthestCorner {}};

    Maybe<ColourInterpolationMethod> colorInterpolationMethod;

    if (copy.Peek().ValueId() == ValueId::In)
    {
      colorInterpolationMethod = parse_property::ConsumeColorInterpolationMethod(copy, state);
      if (!colorInterpolationMethod)
      {
        return null;
      }
    }

    Maybe<parse_property::ShapeKeyword> shape;

    using EllipseSize = specified::RadialGradient::Ellipse::SizeType;
    using Size = Variant<specified::RadialGradient::Extent, specified::Length<NonNegative>, EllipseSize>;
    Maybe<Size> size;

    // First part of grammar, the size/shape clause:
    //
    //   [ [ circle               || <length [0,∞]> ]                          [ at <position> ]? , |
    //     [ ellipse              || <length-percentage [0,∞]>{2} ]            [ at <position> ]? , |
    //     [ [ circle | ellipse ] || <extent-keyword> ]                        [ at <position> ]? , |
    //     at <position> ,
    //   ]?
    for (int i = 0; i < 3; ++i)
    {
      if (copy.Peek().Type() == TokenType::Ident)
      {
        if (auto peekedShape = parse_property::ShapeKeywordFromValueId(copy.Peek().ValueId()))
        {
          if (shape)
          {
            return null;
          }
          shape = *peekedShape;
          copy.DiscardIncludingWhitespace();
        }
        else if (auto peekedExtent = FromValueId<specified::RadialGradient::Extent>(copy.Peek().ValueId()))
        {
          if (size)
          {
            return null;
          }
          size = Size {*peekedExtent};
          copy.DiscardIncludingWhitespace();
        }

        if (!shape && !size)
        {
          break;
        }
      }
      else
      {
        auto rangeCopy = copy;
        auto length1 = css::Parse<specified::LengthPercentage<NonNegative>>(rangeCopy, state);
        if (!length1)
        {
          break;
        }

        if (size)
        {
          return null;
        }

        if (auto length2 = css::Parse<specified::LengthPercentage<NonNegative>>(rangeCopy, state))
        {
          size = Size {EllipseSize {krys::move(*length1), krys::move(*length2)}};
          copy = rangeCopy;

          // Additional increment is necessary since we consumed a second token.
          ++i;
        }
        else
        {
          // Reset to before the first length-percentage, and re-parse to make sure it is a valid
          // <length [0,∞]> production.
          rangeCopy = copy;
          auto length = css::Parse<specified::Length<NonNegative>>(rangeCopy, state);
          if (!length)
          {
            return null;
          }
          size = Size {krys::move(*length)};
          copy = rangeCopy;
        }
      }
    }

    Maybe<specified::Position> position;
    if (parse_property::ConsumeIdent<ValueId::At>(copy))
    {
      position = css::Parse<specified::Position>(copy, state);
      if (!position)
      {
        return null;
      }
    }

    if ((shape || size || position) && !colorInterpolationMethod && copy.Peek().ValueId() == ValueId::In)
    {
      colorInterpolationMethod = parse_property::ConsumeColorInterpolationMethod(copy, state);
      if (!colorInterpolationMethod)
      {
        return null;
      }
    }

    if ((shape || size || position || colorInterpolationMethod) && !parse_property::ConsumeComma(copy))
    {
      return null;
    }

    auto stops = parse_property::ConsumeLinearColorStopList(copy, state);
    if (!stops)
    {
      return null;
    }

    using GradientBox = specified::RadialGradient::GradientBoxType;

    auto consumeGradientBox = [&] -> Maybe<GradientBox>
    {
      if (shape && size)
      {
        switch (*shape)
        {
          case parse_property::ShapeKeyword::Ellipse:
          {
            return SwitchOn(
              krys::move(*size),
              [&](specified::RadialGradient::Extent &&extent) -> Maybe<GradientBox>
              {
                return specified::RadialGradient::Ellipse {
                  .Size = krys::move(extent),
                  .Position = krys::move(position),
                };
              },
              [&](const specified::Length<NonNegative> &) -> Maybe<GradientBox>
              {
                // Ellipses must have two length-percentages specified.
                return null;
              },
              [&](EllipseSize &&size) -> Maybe<GradientBox>
              {
                return specified::RadialGradient::Ellipse {
                  .Size = krys::move(size),
                  .Position = krys::move(position),
                };
              });
          }
          case parse_property::ShapeKeyword::Circle:
          {
            return SwitchOn(
              krys::move(*size),
              [&](specified::RadialGradient::Extent &&extent) -> Maybe<GradientBox>
              {
                return specified::RadialGradient::Circle {
                  .Size = krys::move(extent),
                  .Position = krys::move(position),
                };
              },
              [&](specified::Length<NonNegative> &&length) -> Maybe<GradientBox>
              {
                return specified::RadialGradient::Circle {
                  .Size = krys::move(length),
                  .Position = krys::move(position),
                };
              },
              [&](const EllipseSize &) -> Maybe<GradientBox>
              {
                // Circles must have a maximum of only one length specified.
                return null;
              });
          }
        }
      }

      if (shape)
      {
        switch (*shape)
        {
          case parse_property::ShapeKeyword::Ellipse:
          {
            return specified::RadialGradient::Ellipse {
              .Size = defaultExtent,
              .Position = krys::move(position),
            };
          }
          case parse_property::ShapeKeyword::Circle:
          {
            return specified::RadialGradient::Circle {
              .Size = defaultExtent,
              .Position = krys::move(position),
            };
          }
        }
      }

      if (size)
      {
        return SwitchOn(
          krys::move(*size),
          [&](specified::RadialGradient::Extent &&extent) -> Maybe<GradientBox>
          {
            return specified::RadialGradient::Ellipse {
              .Size = krys::move(extent),
              .Position = krys::move(position),
            };
          },
          [&](specified::Length<NonNegative> &&length) -> Maybe<GradientBox>
          {
            return specified::RadialGradient::Circle {
              .Size = krys::move(length),
              .Position = krys::move(position),
            };
          },
          [&](EllipseSize &&size) -> Maybe<GradientBox>
          {
            return specified::RadialGradient::Ellipse {
              .Size = krys::move(size),
              .Position = krys::move(position),
            };
          });
      }

      // If no size is provided, default to an ellipse.
      return specified::RadialGradient::Ellipse {
        .Size = defaultExtent,
        .Position = krys::move(position),
      };
    };

    auto gradientBox = consumeGradientBox();
    if (!gradientBox)
    {
      return null;
    }

    auto computedColorInterpolationMethod =
      parse_property::ComputeGradientColorInterpolationMethod(colorInterpolationMethod, *stops);

    tokens = copy;
    return specified::RadialGradient {
      .ColourInterpolationMethod = computedColorInterpolationMethod,
      .GradientBox = krys::move(*gradientBox),
      .Stops = krys::move(*stops),
    };
  }

  Maybe<specified::ConicGradient>
    Parse<specified::ConicGradient>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                const NumberParsingOptions &) noexcept
  {
    auto copy = tokens;
    // conic-gradient() = conic-gradient(
    //   [ [ from <angle> ]? [ at <position> ]? ] || <color-interpolation-method>,
    //   <angular-color-stop-list>
    // )

    Maybe<ColourInterpolationMethod> colorInterpolationMethod;

    if (copy.Peek().ValueId() == ValueId::In)
    {
      colorInterpolationMethod = parse_property::ConsumeColorInterpolationMethod(copy, state);
      if (!colorInterpolationMethod)
      {
        return null;
      }
    }

    // NOTE: Conic gradient <angle> specifiers accept unitless zero values.
    // https://drafts.csswg.org/css-images-4/#typedef-conic-gradient-syntax

    Maybe<specified::Angle<>> angle;
    if (parse_property::ConsumeIdent<ValueId::From>(copy))
    {
      angle = css::Parse<specified::Angle<>>(copy, state, {.AllowUnitlessZeroAngle = true});
      if (!angle)
      {
        return null;
      }
    }

    Maybe<specified::Position> position;
    if (parse_property::ConsumeIdent<ValueId::At>(copy))
    {
      position = css::Parse<specified::Position>(copy, state);
      if (!position)
      {
        return null;
      }
    }

    if ((angle || position) && !colorInterpolationMethod && copy.Peek().ValueId() == ValueId::In)
    {
      colorInterpolationMethod = parse_property::ConsumeColorInterpolationMethod(copy, state);
      if (!colorInterpolationMethod)
      {
        return null;
      }
    }

    if (angle || position || colorInterpolationMethod)
    {
      if (!parse_property::ConsumeComma(copy))
      {
        return null;
      }
    }

    auto stops = parse_property::ConsumeAngularColorStopList(copy, state);
    if (!stops)
    {
      return null;
    }

    auto computedColorInterpolationMethod =
      parse_property::ComputeGradientColorInterpolationMethod(colorInterpolationMethod, *stops);

    tokens = copy;
    return specified::ConicGradient {
      .ColourInterpolationMethod = computedColorInterpolationMethod,
      .GradientBox =
        {
          .Angle = krys::move(angle),
          .Position = krys::move(position),
        },
      .Stops = krys::move(*stops),
    };
  }
}
