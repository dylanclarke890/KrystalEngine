/*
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

#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorInterpolationMethodParsing.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/FilterEffectsParsing.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Gradient.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnglePercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Percentage.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Position.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/ResolutionDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableData.hpp"
#include "Krystal.Web/Css/Values/CrossFadeValue.hpp"
#include "Krystal.Web/Css/Values/FilterImageValue.hpp"
#include "Krystal.Web/Css/Values/GradientValue.hpp"
#include "Krystal.Web/Css/Values/ImageSetOptionValue.hpp"
#include "Krystal.Web/Css/Values/ImageSetValue.hpp"
#include "Krystal.Web/Css/Values/ImageValue.hpp"
#include "Krystal.Web/Css/Values/PaintImageValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueListBuilder.hpp"

namespace krys::web::css
{
  namespace parse_property
  {
    // Used by radial gradient consumers internally.
    enum class ShapeKeyword : bool
    {
      Circle,
      Ellipse,
    };

    // MARK: Keyword mappings

    KRYS_NODISCARD static Maybe<css::specified::Vertical> VerticalFromValueId(ValueId id) noexcept
    {
      switch (id)
      {
        case ValueId::Top:
        {
          return css::specified::Vertical {keywords::Top {}};
        }
        case ValueId::Bottom:
        {
          return css::specified::Vertical {keywords::Bottom {}};
        }
        default:
        {
          return null;
        }
      }
    }

    KRYS_NODISCARD static Maybe<css::specified::Horizontal> HorizontalFromValueId(ValueId id) noexcept
    {
      switch (id)
      {
        case ValueId::Left:
        {
          return css::specified::Horizontal {keywords::Left {}};
        }
        case ValueId::Right:
        {
          return css::specified::Horizontal {keywords::Right {}};
        }
        default:
        {
          return null;
        }
      }
    }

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

    KRYS_NODISCARD static Maybe<css::specified::RadialGradient::Extent>
      RadialGradientExtentFromValueId(ValueId id) noexcept
    {
      switch (id)
      {
        case ValueId::ClosestSide:
        {
          return css::specified::RadialGradient::Extent {keywords::ClosestSide {}};
        }
        case ValueId::ClosestCorner:
        {
          return css::specified::RadialGradient::Extent {keywords::ClosestCorner {}};
        }
        case ValueId::FarthestSide:
        {
          return css::specified::RadialGradient::Extent {keywords::FarthestSide {}};
        }
        case ValueId::FarthestCorner:
        {
          return css::specified::RadialGradient::Extent {keywords::FarthestCorner {}};
        }
        default:
        {
          return null;
        }
      }
    }

    // MARK: <color-stop-list> | <angular-color-stop-list>
    // https://drafts.csswg.org/css-images-4/#typedef-color-stop-list

    enum class SupportsColorHints : bool
    {
      No,
      Yes,
    };

    KRYS_NODISCARD static Maybe<css::specified::Color> ConsumeStopColor(TokenRange &tokens,
                                                                        PropertyParserState &state) noexcept
    {
      return ConsumeUnresolvedColor(tokens, state);
    }

    template <SupportsColorHints TSupportsColorHints, typename TStop, typename TConsumer>
    KRYS_NODISCARD static Maybe<css::specified::GradientColorStopList<TStop>>
      ConsumeColorStopList(TokenRange &tokens, PropertyParserState &state,
                           TConsumer consumeStopPosition) noexcept
    {
      typename css::specified::GradientColorStopList<TStop>::Container stops;

      // The first color stop cannot be a color hint.
      bool previousStopWasColorHint = true;
      do
      {
        TStop stop {ConsumeStopColor(tokens, state), consumeStopPosition(tokens)};
        if (!stop.Color && !stop.Position)
        {
          return null;
        }

        // Two color hints in a row are not allowed.
        if (!stop.Color && (TSupportsColorHints == SupportsColorHints::No || previousStopWasColorHint))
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

    template <SupportsColorHints TSupportsColorHints>
    KRYS_NODISCARD static Maybe<css::specified::GradientLinearColorStopList>
      ConsumeLinearColorStopList(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      return ConsumeColorStopList<TSupportsColorHints, css::specified::GradientLinearColorStop>(
        tokens, state, [&](TokenRange &tokens)
        { return MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state); });
    }

    template <SupportsColorHints TSupportsColorHints>
    KRYS_NODISCARD static Maybe<css::specified::GradientAngularColorStopList>
      ConsumeAngularColorStopList(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      // NOTE: Angular color stops accept unitless zero values.
      // https://drafts.csswg.org/css-images-4/#typedef-color-stop-angle

      return ConsumeColorStopList<TSupportsColorHints, css::specified::GradientAngularColorStop>(
        tokens, state,
        [&](TokenRange &tokens)
        {
          return MetaConsumer<css::specified::AnglePercentage<>>::Consume(
            tokens, state, {.UnitlessZeroAngle = AllowUnitlessZero::Yes});
        });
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
      // time, perhaps keeping this information in the PrimitiveValue itself.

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

    // MARK: Standard <gradient> values

    // MARK: <linear-gradient()> | <repeating-linear-gradient()>
    // https://drafts.csswg.org/css-images-4/#linear-gradients

    template <ValueId Name>
    KRYS_NODISCARD static RefPtr<Value> ConsumeLinearGradient(TokenRange &tokens,
                                                              PropertyParserState &state) noexcept
    {
      // <side-or-corner> = [left | right] || [top | bottom]
      // linear-gradient() = linear-gradient(
      //   [ <angle> | to <side-or-corner> ]? || <color-interpolation-method>,
      //   <color-stop-list>
      // )

      using GradientLine = css::specified::LinearGradient::GradientLineType;

      auto consumeKeywordGradientLineKnownHorizontal =
        [&](TokenRange &tokens, css::specified::Horizontal knownHorizontal) -> GradientLine
      {
        if (auto vertical = ConsumeIdentUsingMapping(tokens, VerticalFromValueId))
        {
          return SpaceSeparatedTuple<css::specified::Horizontal, css::specified::Vertical> {knownHorizontal,
                                                                                            *vertical};
        }
        return knownHorizontal;
      };

      auto consumeKeywordGradientLineKnownVertical =
        [&](TokenRange &tokens, css::specified::Vertical knownVertical) -> GradientLine
      {
        if (auto horizontal = ConsumeIdentUsingMapping(tokens, HorizontalFromValueId))
        {
          return SpaceSeparatedTuple<css::specified::Horizontal, css::specified::Vertical> {*horizontal,
                                                                                            knownVertical};
        }
        return knownVertical;
      };

      auto consumeKeywordGradientLine = [&](TokenRange &tokens) -> Maybe<GradientLine>
      {
        krys_debug_assert(tokens.Peek().ValueId() == ValueId::To);
        tokens.Discard();
        tokens.DiscardWhitespace();

        switch (tokens.Peek().ValueId())
        {
          case ValueId::Left:
          {
            tokens.Discard();
            tokens.DiscardWhitespace();
            return consumeKeywordGradientLineKnownHorizontal(tokens,
                                                             css::specified::Horizontal {keywords::Left {}});
          }
          case ValueId::Right:
          {
            tokens.Discard();
            tokens.DiscardWhitespace();
            return consumeKeywordGradientLineKnownHorizontal(tokens,
                                                             css::specified::Horizontal {keywords::Right {}});
          }
          case ValueId::Top:
          {
            tokens.Discard();
            tokens.DiscardWhitespace();
            return consumeKeywordGradientLineKnownVertical(tokens,
                                                           css::specified::Vertical {keywords::Top {}});
          }
          case ValueId::Bottom:
          {
            tokens.Discard();
            tokens.DiscardWhitespace();
            return consumeKeywordGradientLineKnownVertical(tokens,
                                                           css::specified::Vertical {keywords::Bottom {}});
          }
          default:
          {
            return null;
          }
        }
      };

      Maybe<ColourInterpolationMethod> colorInterpolationMethod;

      if (tokens.Peek().ValueId() == ValueId::In)
      {
        colorInterpolationMethod = ConsumeColorInterpolationMethod(tokens, state);
        if (!colorInterpolationMethod)
        {
          return nullptr;
        }
      }

      Maybe<GradientLine> gradientLine;

      // NOTE: Linear gradient <angle> specifiers accept unitless zero values.
      // https://drafts.csswg.org/css-images-4/#typedef-linear-gradient-syntax

      if (auto angle = MetaConsumer<css::specified::Angle<>>::Consume(
            tokens, state, {.UnitlessZeroAngle = AllowUnitlessZero::Yes}))
      {
        gradientLine = GradientLine {krys::move(*angle)};
      }
      else if (tokens.Peek().ValueId() == ValueId::To)
      {
        auto keywordGradientLine = consumeKeywordGradientLine(tokens);
        if (!keywordGradientLine)
        {
          return nullptr;
        }
        gradientLine = krys::move(*keywordGradientLine);
      }

      if (gradientLine && !colorInterpolationMethod && tokens.Peek().ValueId() == ValueId::In)
      {
        colorInterpolationMethod = ConsumeColorInterpolationMethod(tokens, state);
        if (!colorInterpolationMethod)
        {
          return nullptr;
        }
      }

      if (gradientLine || colorInterpolationMethod)
      {
        if (!ConsumeComma(tokens))
        {
          return nullptr;
        }
      }

      auto stops = ConsumeLinearColorStopList<SupportsColorHints::Yes>(tokens, state);
      if (!stops)
      {
        return nullptr;
      }

      auto computedColorInterpolationMethod =
        ComputeGradientColorInterpolationMethod(colorInterpolationMethod, *stops);

      return GradientValue::Create(
        FunctionNotation<Name, css::specified::LinearGradient> {css::specified::LinearGradient {
          .ColourInterpolationMethod = computedColorInterpolationMethod,
          .GradientLine =
            gradientLine.value_or(GradientLine {css::specified::Vertical {keywords::Bottom {}}}),
          .Stops = krys::move(*stops),
        }});
    }

    // MARK: <radial-gradient()> | <repeating-radial-gradient()>
    // https://drafts.csswg.org/css-images-4/#radial-gradients

    template <ValueId Name>
    KRYS_NODISCARD static RefPtr<Value> ConsumeRadialGradient(TokenRange &tokens,
                                                              PropertyParserState &state) noexcept
    {
      // radial-gradient() = radial-gradient(
      //   [[ <ending-shape> || <size> ]? [ at <position> ]? ] || <color-interpolation-method>,
      //   <color-stop-list>
      // )

      const auto defaultExtent = css::specified::RadialGradient::Extent {keywords::FarthestCorner {}};

      Maybe<ColourInterpolationMethod> colorInterpolationMethod;

      if (tokens.Peek().ValueId() == ValueId::In)
      {
        colorInterpolationMethod = ConsumeColorInterpolationMethod(tokens, state);
        if (!colorInterpolationMethod)
        {
          return nullptr;
        }
      }

      Maybe<ShapeKeyword> shape;

      using EllipseSize = css::specified::RadialGradient::Ellipse::SizeType;
      using Size =
        Variant<css::specified::RadialGradient::Extent, css::specified::Length<NonNegative>, EllipseSize>;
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
        if (tokens.Peek().Type() == TokenType::Ident)
        {
          if (auto peekedShape = ShapeKeywordFromValueId(tokens.Peek().ValueId()))
          {
            if (shape)
            {
              return nullptr;
            }
            shape = *peekedShape;
            tokens.Discard();
            tokens.DiscardWhitespace();
          }
          else if (auto peekedExtent = RadialGradientExtentFromValueId(tokens.Peek().ValueId()))
          {
            if (size)
            {
              return nullptr;
            }
            size = Size {*peekedExtent};
            tokens.Discard();
            tokens.DiscardWhitespace();
          }

          if (!shape && !size)
          {
            break;
          }
        }
        else
        {
          auto rangeCopy = tokens;
          auto length1 =
            MetaConsumer<css::specified::LengthPercentage<NonNegative>>::Consume(rangeCopy, state);
          if (!length1)
          {
            break;
          }

          if (size)
          {
            return nullptr;
          }

          if (auto length2 =
                MetaConsumer<css::specified::LengthPercentage<NonNegative>>::Consume(rangeCopy, state))
          {
            size = Size {EllipseSize {krys::move(*length1), krys::move(*length2)}};
            tokens = rangeCopy;

            // Additional increment is necessary since we consumed a second token.
            ++i;
          }
          else
          {
            // Reset to before the first length-percentage, and re-parse to make sure it is a valid
            // <length [0,∞]> production.
            rangeCopy = tokens;
            auto length = MetaConsumer<css::specified::Length<NonNegative>>::Consume(rangeCopy, state);
            if (!length)
            {
              return nullptr;
            }
            size = Size {krys::move(*length)};
            tokens = rangeCopy;
          }
        }
      }

      Maybe<css::specified::Position> position;
      if (ConsumeIdentRaw<ValueId::At>(tokens))
      {
        position = ConsumePositionUnresolved(tokens, state);
        if (!position)
        {
          return nullptr;
        }
      }

      if ((shape || size || position) && !colorInterpolationMethod && tokens.Peek().ValueId() == ValueId::In)
      {
        colorInterpolationMethod = ConsumeColorInterpolationMethod(tokens, state);
        if (!colorInterpolationMethod)
        {
          return nullptr;
        }
      }

      if ((shape || size || position || colorInterpolationMethod) && !ConsumeComma(tokens))
      {
        return nullptr;
      }

      auto stops = ConsumeLinearColorStopList<SupportsColorHints::Yes>(tokens, state);
      if (!stops)
      {
        return nullptr;
      }

      using GradientBox = css::specified::RadialGradient::GradientBoxType;

      auto consumeGradientBox = [&] -> Maybe<GradientBox>
      {
        if (shape && size)
        {
          switch (*shape)
          {
            case ShapeKeyword::Ellipse:
            {
              return SwitchOn(
                krys::move(*size),
                [&](css::specified::RadialGradient::Extent &&extent) -> Maybe<GradientBox>
                {
                  return css::specified::RadialGradient::Ellipse {
                    .Size = krys::move(extent),
                    .Position = krys::move(position),
                  };
                },
                [&](const css::specified::Length<NonNegative> &) -> Maybe<GradientBox>
                {
                  // Ellipses must have two length-percentages specified.
                  return null;
                },
                [&](EllipseSize &&size) -> Maybe<GradientBox>
                {
                  return css::specified::RadialGradient::Ellipse {
                    .Size = krys::move(size),
                    .Position = krys::move(position),
                  };
                });
            }
            case ShapeKeyword::Circle:
            {
              return SwitchOn(
                krys::move(*size),
                [&](css::specified::RadialGradient::Extent &&extent) -> Maybe<GradientBox>
                {
                  return css::specified::RadialGradient::Circle {
                    .Size = krys::move(extent),
                    .Position = krys::move(position),
                  };
                },
                [&](css::specified::Length<NonNegative> &&length) -> Maybe<GradientBox>
                {
                  return css::specified::RadialGradient::Circle {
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
            case ShapeKeyword::Ellipse:
            {
              return css::specified::RadialGradient::Ellipse {
                .Size = defaultExtent,
                .Position = krys::move(position),
              };
            }
            case ShapeKeyword::Circle:
            {
              return css::specified::RadialGradient::Circle {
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
            [&](css::specified::RadialGradient::Extent &&extent) -> Maybe<GradientBox>
            {
              return css::specified::RadialGradient::Ellipse {
                .Size = krys::move(extent),
                .Position = krys::move(position),
              };
            },
            [&](css::specified::Length<NonNegative> &&length) -> Maybe<GradientBox>
            {
              return css::specified::RadialGradient::Circle {
                .Size = krys::move(length),
                .Position = krys::move(position),
              };
            },
            [&](EllipseSize &&size) -> Maybe<GradientBox>
            {
              return css::specified::RadialGradient::Ellipse {
                .Size = krys::move(size),
                .Position = krys::move(position),
              };
            });
        }

        // If no size is provided, default to an ellipse.
        return css::specified::RadialGradient::Ellipse {
          .Size = defaultExtent,
          .Position = krys::move(position),
        };
      };

      auto gradientBox = consumeGradientBox();
      if (!gradientBox)
      {
        return nullptr;
      }

      auto computedColorInterpolationMethod =
        ComputeGradientColorInterpolationMethod(colorInterpolationMethod, *stops);

      return GradientValue::Create(
        FunctionNotation<Name, css::specified::RadialGradient> {css::specified::RadialGradient {
          .ColourInterpolationMethod = computedColorInterpolationMethod,
          .GradientBox = krys::move(*gradientBox),
          .Stops = krys::move(*stops),
        }});
    }

    // MARK: <conic-gradient()> | <repeating-conic-gradient()>
    // https://drafts.csswg.org/css-images-4/#conic-gradient-syntax

    template <ValueId Name>
    KRYS_NODISCARD static RefPtr<Value> ConsumeConicGradient(TokenRange &tokens,
                                                             PropertyParserState &state) noexcept
    {
      // conic-gradient() = conic-gradient(
      //   [ [ from <angle> ]? [ at <position> ]? ] || <color-interpolation-method>,
      //   <angular-color-stop-list>
      // )

      Maybe<ColourInterpolationMethod> colorInterpolationMethod;

      if (tokens.Peek().ValueId() == ValueId::In)
      {
        colorInterpolationMethod = ConsumeColorInterpolationMethod(tokens, state);
        if (!colorInterpolationMethod)
        {
          return nullptr;
        }
      }

      // NOTE: Conic gradient <angle> specifiers accept unitless zero values.
      // https://drafts.csswg.org/css-images-4/#typedef-conic-gradient-syntax

      Maybe<css::specified::Angle<>> angle;
      if (ConsumeIdentRaw<ValueId::From>(tokens))
      {
        angle = MetaConsumer<css::specified::Angle<>>::Consume(tokens, state,
                                                               {.UnitlessZeroAngle = AllowUnitlessZero::Yes});
        if (!angle)
        {
          return nullptr;
        }
      }

      Maybe<css::specified::Position> position;
      if (ConsumeIdentRaw<ValueId::At>(tokens))
      {
        position = ConsumePositionUnresolved(tokens, state);
        if (!position)
        {
          return nullptr;
        }
      }

      if ((angle || position) && !colorInterpolationMethod && tokens.Peek().ValueId() == ValueId::In)
      {
        colorInterpolationMethod = ConsumeColorInterpolationMethod(tokens, state);
        if (!colorInterpolationMethod)
        {
          return nullptr;
        }
      }

      if (angle || position || colorInterpolationMethod)
      {
        if (!ConsumeComma(tokens))
        {
          return nullptr;
        }
      }

      auto stops = ConsumeAngularColorStopList<SupportsColorHints::Yes>(tokens, state);
      if (!stops)
      {
        return nullptr;
      }

      auto computedColorInterpolationMethod =
        ComputeGradientColorInterpolationMethod(colorInterpolationMethod, *stops);

      return GradientValue::Create(
        FunctionNotation<Name, css::specified::ConicGradient> {css::specified::ConicGradient {
          .ColourInterpolationMethod = computedColorInterpolationMethod,
          .GradientBox =
            {
              .Angle = krys::move(angle),
              .Position = krys::move(position),
            },
          .Stops = krys::move(*stops),
        }});
    }

    // MARK: <cross-fade()>

    KRYS_NODISCARD static RefPtr<Value> ConsumeCrossFade(TokenRange &args,
                                                         PropertyParserState &state) noexcept
    {
      // FIXME: The current CSS Images spec has a pretty different construction than is being parsed here:
      //
      //    cross-fade() = cross-fade( <cf-image># )
      //    <cf-image> = <percentage [0,100]>? && [ <image> | <color> ]
      //
      //  https://drafts.csswg.org/css-images-4/#funcdef-cross-fade

      auto fromImageValueOrNone = ConsumeImageOrNone(args, state);
      if (!fromImageValueOrNone || !ConsumeComma(args))
      {
        return nullptr;
      }

      auto toImageValueOrNone = ConsumeImageOrNone(args, state);
      if (!toImageValueOrNone || !ConsumeComma(args))
      {
        return nullptr;
      }

      auto value = ConsumePercentageDividedBy100OrNumber(args, state);
      if (!value)
      {
        return nullptr;
      }

      if (value->IsNumber())
      {
        if (auto numberValue = value->ResolveAsNumberIfNotCalc();
            numberValue && (*numberValue < 0 || *numberValue > 1))
        {
          value = PrimitiveValue::Create(ClampTo<double>(*numberValue, 0.0, 1.0));
        }
      }

      return CrossFadeValue::Create(krys::move(fromImageValueOrNone), krys::move(toImageValueOrNone),
                                    krys::move(value));
    }

    // MARK: <filter()>

    KRYS_NODISCARD static RefPtr<Value> ConsumeFilterImage(TokenRange &args,
                                                           PropertyParserState &state) noexcept
    {
      // FIXME: The current Filter Effects spec has a different construction than is being parsed here:
      //
      //    filter() = filter( [ <image> | <string> ], <filter-value-list> )
      //
      //  https://drafts.csswg.org/filter-effects-1/#funcdef-filter
      //
      // Importantly, `none` is not a valid value for either parameter.

      auto imageValueOrNone = ConsumeImageOrNone(args, state);
      if (!imageValueOrNone || !ConsumeComma(args))
      {
        return nullptr;
      }

      auto filter = ConsumeUnresolvedFilter(args, state);
      if (!filter)
      {
        return nullptr;
      }

      return FilterImageValue::Create(krys::move(imageValueOrNone), krys::move(*filter));
    }

    // MARK: <paint()>
    // https://drafts.css-houdini.org/css-paint-api/#funcdef-paint

    KRYS_NODISCARD static RefPtr<Value> ConsumeCustomPaint(TokenRange &args, PropertyParserState &) noexcept
    {
      if (args.Peek().Type() != TokenType::Ident)
      {
        return nullptr;
      }

      auto name = CSSOMString(args.ConsumeIncludingWhitespace().IdentCodePoints());

      if (!args.IsAtEnd() && args.Peek().Type() != TokenType::Comma)
      {
        return nullptr;
      }

      if (!args.IsAtEnd())
      {
        args.Discard();
      }

      auto argumentList = VariableData::Create(args.ConsumeAll());
      return PaintImageValue::Create(krys::move(name), krys::move(argumentList));
    }

    // MARK: <image-set()>

    struct ImageSetTypeFunctionRaw
    {
      CSSOMString Value;

      KRYS_NODISCARD bool operator==(const ImageSetTypeFunctionRaw &) const noexcept = default;
    };

    using ImageSetTypeFunction = ImageSetTypeFunctionRaw;

    struct ImageSetTypeFunctionRawKnownTokenTypeFunctionConsumer
    {
      constexpr static TokenType TokenType = TokenType::Function;

      KRYS_NODISCARD static Maybe<ImageSetTypeFunctionRaw> Consume(TokenRange &tokens, PropertyParserState &,
                                                                   const AllowedSymbols &,
                                                                   PropertyParserOptions) noexcept
      {
        krys_debug_assert(tokens.Peek().Type() == TokenType::Function);
        if (tokens.Peek().FunctionId() != ValueId::Type)
        {
          return null;
        }

        auto rangeCopy = tokens;
        auto typeArg = ConsumeFunction(rangeCopy);
        if (typeArg.Peek().Type() != TokenType::String)
        {
          return null;
        }

        auto result = ConsumeStringRaw(typeArg);
        if (!typeArg.IsAtEnd())
        {
          return null;
        }

        tokens = rangeCopy;
        return ImageSetTypeFunctionRaw {CSSOMString(result)};
      }
    };
  }

  template <>
  struct ConsumerDefinition<parse_property::ImageSetTypeFunction>
  {
    using FunctionToken = parse_property::ImageSetTypeFunctionRawKnownTokenTypeFunctionConsumer;
  };

  namespace parse_property
  {
    // MARK: Image Set Resolution + Type Function

    KRYS_NODISCARD static RefPtr<PrimitiveValue>
      ConsumeImageSetResolutionOrTypeFunction(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      // [ <resolution> || type(<string>) ]
      //
      //   as part of
      //
      // <image-set()> = image-set( <image-set-option># )
      // <image-set-option> = [ <image> | <string> ] [ <resolution> || type(<string>) ]?

      return MetaConsumer<css::specified::Resolution<>, ImageSetTypeFunction>::Consume(
               tokens, state, [&](const ImageSetTypeFunction &typeFunction) -> RefPtr<PrimitiveValue>
               { return PrimitiveValue::Create(typeFunction.Value); },
               [&](const css::specified::Resolution<> &resolution) -> RefPtr<PrimitiveValue>
               { return PrimitiveValueResolverBase::Resolve(resolution); })
        .value_or(nullptr);
    }

    // https://w3c.github.io/csswg-drafts/css-images-4/#image-set-notation
    KRYS_NODISCARD static RefPtr<ImageSetOptionValue>
      ConsumeImageSetOption(TokenRange &tokens, PropertyParserState &state,
                            EnumSet<AllowedImageType> allowedImageTypes) noexcept
    {
      auto image = ConsumeImage(tokens, state, allowedImageTypes);
      if (!image)
      {
        return nullptr;
      }

      auto result = ImageSetOptionValue::Create(krys::move(image));

      RefPtr<PrimitiveValue> resolution;
      RefPtr<PrimitiveValue> type;

      // Optional resolution and type in any order.
      for (size_t i = 0; i < 2 && !tokens.IsAtEnd(); ++i)
      {
        if (auto optionalArgument = ConsumeImageSetResolutionOrTypeFunction(tokens, state))
        {
          if ((resolution && optionalArgument->IsResolution()) || (type && optionalArgument->IsString()))
          {
            return nullptr;
          }

          if (optionalArgument->IsResolution())
          {
            resolution = optionalArgument;
            result->SetResolution(krys::move(optionalArgument));
            continue;
          }

          if (optionalArgument->IsString())
          {
            type = optionalArgument;
            result->SetType(type->StringValue());
            continue;
          }
        }
        break;
      }

      if (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Comma)
      {
        return nullptr;
      }

      return result;
    }

    KRYS_NODISCARD static RefPtr<Value> ConsumeImageSet(TokenRange &args, PropertyParserState &state,
                                                        EnumSet<AllowedImageType> allowedImageTypes) noexcept
    {
      ValueListBuilder imageSet;
      do
      {
        auto option = ConsumeImageSetOption(args, state, allowedImageTypes);
        if (!option)
        {
          return nullptr;
        }

        imageSet.push_back(krys::move(option));
      } while (ConsumeComma(args));

      return ImageSetValue::Create(krys::move(imageSet));
    }

    // MARK: <image>
    // https://drafts.csswg.org/css-images-4/#image-values

    RefPtr<Value> ConsumeImage(TokenRange &tokens, PropertyParserState &state,
                               EnumSet<AllowedImageType> allowedImageTypes) noexcept
    {
      if (tokens.Peek().Type() == TokenType::String
          && allowedImageTypes.contains(AllowedImageType::RawStringAsUrl))
      {
        auto imageUrl =
          css::specified::CompleteUrl(CSSOMString(tokens.Peek().IdentCodePoints()), state.Context);
        if (!imageUrl)
        {
          return nullptr;
        }

        tokens.Discard();
        tokens.DiscardWhitespace();
        return ImageValue::Create(krys::move(*imageUrl));
      }

      if (tokens.Peek().Type() == TokenType::Function)
      {
        auto consumeGeneratedImage = [&](auto consumer) -> RefPtr<Value>
        {
          if (!allowedImageTypes.contains(AllowedImageType::GeneratedImage))
          {
            return nullptr;
          }

          auto rangeCopy = tokens;
          auto args = ConsumeFunction(rangeCopy);
          RefPtr<Value> result = consumer(args);
          if (!result || !args.IsAtEnd())
          {
            return nullptr;
          }

          tokens = rangeCopy;
          return result;
        };

        auto consumeImageSetImage = [&](auto consumer) -> RefPtr<Value>
        {
          if (!allowedImageTypes.contains(AllowedImageType::ImageSet))
          {
            return nullptr;
          }

          auto rangeCopy = tokens;
          auto args = ConsumeFunction(rangeCopy);
          RefPtr<Value> result = consumer(args);
          if (!result || !args.IsAtEnd())
          {
            return nullptr;
          }

          tokens = rangeCopy;
          return result;
        };

        auto functionId = tokens.Peek().FunctionId();
        switch (functionId)
        {
          case ValueId::RadialGradient:
          {
            return consumeGeneratedImage(
              [&](TokenRange &args) { return ConsumeRadialGradient<ValueId::RadialGradient>(args, state); });
          }
          case ValueId::RepeatingRadialGradient:
          {
            return consumeGeneratedImage(
              [&](TokenRange &args)
              { return ConsumeRadialGradient<ValueId::RepeatingRadialGradient>(args, state); });
          }
          case ValueId::RepeatingLinearGradient:
          {
            return consumeGeneratedImage(
              [&](TokenRange &args)
              { return ConsumeLinearGradient<ValueId::RepeatingLinearGradient>(args, state); });
          }
          case ValueId::LinearGradient:
          {
            return consumeGeneratedImage(
              [&](TokenRange &args) { return ConsumeLinearGradient<ValueId::LinearGradient>(args, state); });
          }
          case ValueId::ConicGradient:
          {
            return consumeGeneratedImage(
              [&](TokenRange &args) { return ConsumeConicGradient<ValueId::ConicGradient>(args, state); });
          }
          case ValueId::RepeatingConicGradient:
          {
            return consumeGeneratedImage(
              [&](TokenRange &args)
              { return ConsumeConicGradient<ValueId::RepeatingConicGradient>(args, state); });
          }
          case ValueId::CrossFade:
          {
            return consumeGeneratedImage([&](TokenRange &args) { return ConsumeCrossFade(args, state); });
          }
          case ValueId::Filter:
          {
            return consumeGeneratedImage([&](TokenRange &args) { return ConsumeFilterImage(args, state); });
          }
          case ValueId::Paint:
          {
            return consumeGeneratedImage([&](TokenRange &args) { return ConsumeCustomPaint(args, state); });
          }
          case ValueId::ImageSet:
          {
            return consumeImageSetImage(
              [&](TokenRange &args)
              {
                return ConsumeImageSet(args, state,
                                       (allowedImageTypes | AllowedImageType::RawStringAsUrl)
                                         - AllowedImageType::ImageSet);
              });
          }
          default:
          {
            break;
          }
        }
      }

      if (allowedImageTypes.contains(AllowedImageType::UrlFunction))
      {
        if (auto imageUrl = ConsumeUrlRaw(
              tokens, state,
              AllowedUrlModifiers {AllowedUrlModifier::CrossOrigin, AllowedUrlModifier::ReferrerPolicy}))
        {
          return ImageValue::Create(krys::move(*imageUrl));
        }
      }

      return nullptr;
    }

    // MARK: <image> | none

    RefPtr<Value> ConsumeImageOrNone(TokenRange &tokens, PropertyParserState &state,
                                     EnumSet<AllowedImageType> allowedImageTypes) noexcept
    {
      if (tokens.Peek().ValueId() == ValueId::None)
      {
        return ConsumeIdent(tokens);
      }

      return ConsumeImage(tokens, state, allowedImageTypes);
    }
  }
}
