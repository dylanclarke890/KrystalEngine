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

#include "Krystal.Web/Css/Modules/Borders/BordersParsing.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/BackgroundsParsing.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderRadius.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BoxShadow.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BoxShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/CornerShapeValue.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Pairs.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Quads.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/TreeParser.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueCreation.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyShorthandFunctions.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

namespace krys::web::css::parse_property
{
  namespace
  {
    struct BorderShorthandComponents
    {
      RefPtr<Value> Width;
      RefPtr<Value> Style;
      RefPtr<Value> Color;
    };

    KRYS_NODISCARD inline Maybe<BorderShorthandComponents>
      ConsumeBorderShorthandComponents(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      BorderShorthandComponents components {};

      while (!components.Width || !components.Style || !components.Color)
      {
        if (!components.Width)
        {
          components.Width =
            PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::BorderLeftWidth, state);

          if (components.Width)
          {
            continue;
          }
        }

        if (!components.Style)
        {
          components.Style =
            PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::BorderLeftStyle, state);

          if (components.Style)
          {
            continue;
          }
        }

        if (!components.Color)
        {
          components.Color =
            PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::BorderLeftColor, state);

          if (components.Color)
          {
            continue;
          }
        }

        break;
      }

      if (!components.Width && !components.Style && !components.Color)
      {
        return {};
      }

      if (!tokens.IsAtEnd())
      {
        return {};
      }

      return components;
    }
  }

  template <typename ElementType>
  static void Complete4Sides(Array<ElementType, 4uz> &sides) noexcept
  {
    if (!sides[1])
    {
      sides[1] = sides[0];
    }

    if (!sides[2])
    {
      sides[2] = sides[0];
    }

    if (!sides[3])
    {
      sides[3] = sides[1];
    }
  }

  // MARK: - Border Radius

  Maybe<css::specified::BorderRadius> ConsumeUnresolvedBorderRadius(TokenRange &tokens,
                                                                    PropertyParserState &state) noexcept
  {
    // <'border-radius'> = <length-percentage [0,∞]>{1,4} [ / <length-percentage [0,∞]>{1,4} ]?
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-radius

    using OptionalRadiiForAxis = Array<Maybe<css::specified::LengthPercentage<NonNegative>>, 4uz>;

    OptionalRadiiForAxis horizontalRadii;
    size_t i = 0uz;
    for (; i < 4uz && !tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Delim; ++i)
    {
      horizontalRadii[i] =
        MetaConsumer<css::specified::LengthPercentage<NonNegative>>::Consume(tokens, state);
      if (!horizontalRadii[i])
      {
        return {};
      }
    }

    if (!horizontalRadii[0])
    {
      return {};
    }

    if (tokens.IsAtEnd())
    {
      auto horizontal =
        CompleteQuadFromArray<css::specified::BorderRadius::Axis>(krys::move(horizontalRadii));
      auto vertical = horizontal; // Copy `horizontal` radii to `vertical`.

      return css::specified::BorderRadius {.Horizontal = krys::move(horizontal),
                                           .Vertical = krys::move(vertical)};
    }

    if (!ConsumeSlash(tokens))
    {
      return {};
    }

    OptionalRadiiForAxis verticalRadii;
    for (size_t j = 0uz; j < 4uz && !tokens.IsAtEnd(); ++j)
    {
      verticalRadii[j] = MetaConsumer<css::specified::LengthPercentage<NonNegative>>::Consume(tokens, state);
      if (!verticalRadii[j])
      {
        return {};
      }
    }

    if (!verticalRadii[0] || !tokens.IsAtEnd())
    {
      return {};
    }

    return css::specified::BorderRadius {
      .Horizontal = CompleteQuadFromArray<css::specified::BorderRadius::Axis>(krys::move(horizontalRadii)),
      .Vertical = CompleteQuadFromArray<css::specified::BorderRadius::Axis>(krys::move(verticalRadii))};
  }

  RefPtr<Value> ConsumeBorderRadiusCorner(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using Corner = css::specified::BorderRadius::Corner;
    auto corner = ConsumeOneOrTwo<Corner, Corner::value_type>(tokens, state);
    if (!corner)
    {
      return nullptr;
    }
    return TypedValue<Corner>::Create(krys::move(*corner));
  }

  // MARK: - Border Image

  /// @brief One to four edges, each consumed by @p consume, completed as the box edges are.
  template <typename T, typename F>
  KRYS_NODISCARD static Maybe<MinimallySerialisingSpaceSeparatedRectEdges<T>>
    ConsumeBorderImageEdges(F consume) noexcept
  {
    Array<Maybe<T>, 4uz> edges;
    for (auto &edge : edges)
    {
      edge = consume();
      if (!edge)
      {
        break;
      }
    }
    if (!edges[0])
    {
      return null;
    }
    return CompleteQuadFromArray<MinimallySerialisingSpaceSeparatedRectEdges<T>>(krys::move(edges));
  }

  RefPtr<Value> ConsumeBorderImageSlice(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'border-image-slice'> = [<number [0,∞]> | <percentage [0,∞]>]{1,4} && fill?
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-slice
    using css::specified::BorderImageSliceValue;

    Maybe<keywords::Fill> fill;
    if (ConsumeIdentRaw<ValueId::Fill>(tokens))
    {
      fill = keywords::Fill {};
    }

    auto slices = ConsumeBorderImageEdges<BorderImageSliceValue>(
      [&] -> Maybe<BorderImageSliceValue>
      {
        if (auto percentage =
              MetaConsumer<css::specified::Percentage<NonNegative, float>>::Consume(tokens, state))
        {
          return BorderImageSliceValue {krys::move(*percentage)};
        }
        if (auto number = MetaConsumer<css::specified::Number<NonNegative, float>>::Consume(tokens, state))
        {
          return BorderImageSliceValue {krys::move(*number)};
        }
        return null;
      });
    if (!slices)
    {
      return nullptr;
    }

    if (ConsumeIdentRaw<ValueId::Fill>(tokens))
    {
      if (fill)
      {
        return nullptr;
      }
      fill = keywords::Fill {};
    }

    return TypedValue<css::specified::BorderImageSlice>::Create(
      css::specified::BorderImageSlice {.Values = krys::move(*slices), .Fill = fill});
  }

  RefPtr<Value> ConsumeBorderImageWidth(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'border-image-width'> = [ <length-percentage [0,∞]> | <number [0,∞]> | auto ]{1,4}
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-width
    using css::specified::BorderImageWidthValue;

    auto widths = ConsumeBorderImageEdges<BorderImageWidthValue>(
      [&] -> Maybe<BorderImageWidthValue>
      {
        // A number comes first, so a unitless length is the number it's ambiguous with.
        if (auto number = MetaConsumer<css::specified::Number<NonNegative, float>>::Consume(tokens, state))
        {
          return BorderImageWidthValue {krys::move(*number)};
        }
        // FIXME: Figure out and document why the parser mode is overridden here, or remove it.
        if (auto length = MetaConsumer<css::specified::LengthPercentage<NonNegative, float>>::Consume(
              tokens, state, PropertyParserOptions {.OverrideParserMode = ParserMode::HTMLStandard}))
        {
          return BorderImageWidthValue {krys::move(*length)};
        }
        if (ConsumeIdentRaw<ValueId::Auto>(tokens))
        {
          return BorderImageWidthValue {keywords::Auto {}};
        }
        return null;
      });
    if (!widths)
    {
      return nullptr;
    }
    return TypedValue<css::specified::BorderImageWidth>::Create(
      css::specified::BorderImageWidth {krys::move(*widths)});
  }

  RefPtr<Value> ConsumeBorderImageOutset(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'border-image-outset'> = [ <length [0,∞]> | <number [0,∞]> ]{1,4}
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-outset
    using css::specified::BorderImageOutsetValue;

    auto outsets = ConsumeBorderImageEdges<BorderImageOutsetValue>(
      [&] -> Maybe<BorderImageOutsetValue>
      {
        if (auto number = MetaConsumer<css::specified::Number<NonNegative, float>>::Consume(tokens, state))
        {
          return BorderImageOutsetValue {krys::move(*number)};
        }
        if (auto length = MetaConsumer<css::specified::Length<NonNegative, float>>::Consume(tokens, state))
        {
          return BorderImageOutsetValue {krys::move(*length)};
        }
        return null;
      });
    if (!outsets)
    {
      return nullptr;
    }
    return TypedValue<css::specified::BorderImageOutset>::Create(
      css::specified::BorderImageOutset {krys::move(*outsets)});
  }

  RefPtr<Value> ConsumeBorderImageRepeat(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <'border-image-repeat'> = [ stretch | repeat | round | space ]{1,2}
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-repeat
    using css::specified::BorderImageRepeatRule;

    auto consumeRule = [&] -> Maybe<BorderImageRepeatRule>
    {
      auto valueId =
        ConsumeIdentRaw<ValueId::Stretch, ValueId::Repeat, ValueId::Round, ValueId::Space>(tokens);
      if (!valueId)
      {
        return null;
      }
      switch (*valueId)
      {
        case ValueId::Stretch: return BorderImageRepeatRule {keywords::Stretch {}};
        case ValueId::Repeat:  return BorderImageRepeatRule {keywords::Repeat {}};
        case ValueId::Round:   return BorderImageRepeatRule {keywords::Round {}};
        default:               return BorderImageRepeatRule {keywords::Space {}};
      }
    };

    auto horizontal = consumeRule();
    if (!horizontal)
    {
      return nullptr;
    }
    // A single rule is for both directions.
    auto vertical = consumeRule().value_or(*horizontal);
    return TypedValue<css::specified::BorderImageRepeat>::Create(
      css::specified::BorderImageRepeat {{krys::move(*horizontal), krys::move(vertical)}});
  }

  Maybe<css::specified::BorderImage> ConsumeBorderImageComponents(TokenRange &tokens,
                                                                  PropertyParserState &state) noexcept
  {
    // <'border-image'> = <'border-image-source'>
    //                 || <'border-image-slice'> [ / <'border-image-width'> | / <'border-image-width'>? /
    //                 <'border-image-outset'> ]?
    //                 || <'border-image-repeat'>
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image

    // The typed value the part's consumer made.
    auto partOf = []<typename T>(RefPtr<Value> &&value) -> Maybe<T>
    {
      if (!value)
      {
        return null;
      }
      return Downcast<TypedValue<T>>(*value).Get();
    };

    css::specified::BorderImage components;
    do
    {
      if (!components.Source)
      {
        components.Source =
          partOf.template operator()<css::specified::ImageOrNone>(ConsumeImageOrNone(tokens, state));
        if (components.Source)
        {
          continue;
        }
      }
      if (!components.Repeat)
      {
        components.Repeat = partOf.template operator()<css::specified::BorderImageRepeat>(
          ConsumeBorderImageRepeat(tokens, state));
        if (components.Repeat)
        {
          continue;
        }
      }
      if (!components.Slice)
      {
        components.Slice = partOf.template operator()<css::specified::BorderImageSlice>(
          ConsumeBorderImageSlice(tokens, state));
        if (components.Slice)
        {
          krys_debug_assert(!components.Width && !components.Outset);
          if (ConsumeSlash(tokens))
          {
            components.Width = partOf.template operator()<css::specified::BorderImageWidth>(
              ConsumeBorderImageWidth(tokens, state));
            if (ConsumeSlash(tokens))
            {
              components.Outset = partOf.template operator()<css::specified::BorderImageOutset>(
                ConsumeBorderImageOutset(tokens, state));
              if (!components.Outset)
              {
                return null;
              }
            }
            else if (!components.Width)
            {
              return null;
            }
          }
        }
        else
        {
          return null;
        }
      }
      else
      {
        return null;
      }
    } while (!tokens.IsAtEnd());

    return components;
  }

  /// @brief The longhands of `border-image` or `mask-border`, @p longhands in its order: each part as its
  /// typed value, or null (its initial value) when it's left out.
  void AddBorderImageLonghands(PropertyParserState &state, PropertyParserResult &result,
                               const css::specified::BorderImage &components,
                               const Array<PropertyId, 5uz> &longhands) noexcept
  {
    auto add = [&]<typename T>(PropertyId longhand, const Maybe<T> &part)
    {
      RefPtr<Value> value;
      if (part)
      {
        value = TypedValue<T>::Create(*part);
      }
      result.AddPropertyForCurrentShorthand(state, longhand, krys::move(value));
    };
    add(longhands[0uz], components.Source);
    add(longhands[1uz], components.Slice);
    add(longhands[2uz], components.Width);
    add(longhands[3uz], components.Outset);
    add(longhands[4uz], components.Repeat);
  }

  // MARK: - Box Shadows

  KRYS_NODISCARD static Maybe<css::specified::BoxShadow>
    ConsumeSingleUnresolvedBoxShadow(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <box-shadow> = <color>? && [<length>{2} <length [0,∞]>? <length>?] && inset?
    // https://drafts.csswg.org/css-backgrounds/#propdef-box-shadow

    auto rangeCopy = tokens;

    Maybe<css::specified::Color> color;
    Maybe<css::specified::Length<AllUnzoomed>> x;
    Maybe<css::specified::Length<AllUnzoomed>> y;
    Maybe<css::specified::Length<NonNegativeUnzoomed>> blur;
    Maybe<css::specified::Length<AllUnzoomed>> spread;
    Maybe<keywords::Inset> inset;

    for (size_t i = 0uz; i < 3uz; i++)
    {
      if (rangeCopy.IsAtEnd())
      {
        break;
      }

      const Token &nextToken = rangeCopy.Peek();
      // If we have come to a comma (e.g. if this range represents a comma-separated list of <shadow>s), we
      // are done parsing this <shadow>.
      if (nextToken.Type() == TokenType::Comma)
      {
        break;
      }

      if (nextToken.ValueId() == ValueId::Inset)
      {
        if (inset)
        {
          return {};
        }

        rangeCopy.Discard();
        rangeCopy.DiscardWhitespace();
        inset = keywords::Inset {};
        continue;
      }

      auto maybeColor = ConsumeUnresolvedColor(rangeCopy, state);
      if (maybeColor)
      {
        // If we just parsed a color but already had one, the given token range is
        // not a valid <shadow>.
        if (color)
        {
          return {};
        }

        color = krys::move(*maybeColor);
        continue;
      }

      // If the current token is neither a color nor the `inset` keyword, it must be
      // the lengths component of this value.
      if (x || y || blur || spread)
      {
        // If we've already parsed these lengths, the given value is invalid as there
        // cannot be two lengths components in a single <shadow> value.
        return {};
      }

      x = MetaConsumer<css::specified::Length<AllUnzoomed>>::Consume(rangeCopy, state);
      if (!x)
      {
        return {};
      }

      y = MetaConsumer<css::specified::Length<AllUnzoomed>>::Consume(rangeCopy, state);
      if (!y)
      {
        return {};
      }

      const auto &token = rangeCopy.Peek();

      // The explicit check for calc() is unfortunate. This is ensuring that we only fail
      // parsing if there is a length, but it fails the range check.
      if (token.Type() == TokenType::Dimension || token.Type() == TokenType::Number
          || (token.Type() == TokenType::Function
              && css::specified::calc::IsCalcFunction(token.FunctionId())))
      {
        blur = MetaConsumer<css::specified::Length<NonNegativeUnzoomed>>::Consume(rangeCopy, state);
        if (!blur)
        {
          return {};
        }
      }

      if (blur)
      {
        spread = MetaConsumer<css::specified::Length<AllUnzoomed>>::Consume(rangeCopy, state);
      }
    }

    if (!y)
    {
      return {};
    }

    tokens = rangeCopy;

    return css::specified::BoxShadow {.Color = krys::move(color),
                                      .Location = {krys::move(*x), krys::move(*y)},
                                      .Blur = krys::move(blur),
                                      .Spread = krys::move(spread),
                                      .Inset = krys::move(inset)};
  }

  KRYS_NODISCARD static Maybe<css::specified::BoxShadowProperty::List>
    ConsumeUnresolvedBoxShadowList(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto rangeCopy = tokens;

    css::specified::BoxShadowProperty::List list;

    do
    {
      auto shadow = ConsumeSingleUnresolvedBoxShadow(rangeCopy, state);
      if (!shadow)
      {
        return {};
      }

      list.Value.push_back(krys::move(*shadow));
    } while (ConsumeComma(rangeCopy));

    tokens = rangeCopy;

    return list;
  }

  KRYS_NODISCARD static Maybe<css::specified::BoxShadowProperty>
    ConsumeUnresolvedBoxShadow(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (tokens.Peek().ValueId() == ValueId::None)
    {
      tokens.Discard();
      tokens.DiscardWhitespace();
      return css::specified::BoxShadowProperty {keywords::None {}};
    }

    if (auto boxShadowList = ConsumeUnresolvedBoxShadowList(tokens, state))
    {
      return css::specified::BoxShadowProperty {krys::move(*boxShadowList)};
    }

    return {};
  }

  RefPtr<Value> ConsumeBoxShadow(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'box-shadow'> = none | <shadow>#
    // https://drafts.csswg.org/css-backgrounds/#propdef-box-shadow

    if (auto property = ConsumeUnresolvedBoxShadow(tokens, state))
    {
      return TypedValue<css::specified::BoxShadowProperty>::Create(krys::move(*property));
    }

    return nullptr;
  }

  // MARK: - Shorthands

  bool ConsumeBorderShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                              PropertyParserResult &result) noexcept
  {
    auto components = ConsumeBorderShorthandComponents(tokens, state);
    if (!components)
    {
      return false;
    }

    result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::BorderWidth,
                                                 krys::move(components->Width), state.Important);
    result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::BorderStyle,
                                                 krys::move(components->Style), state.Important);
    result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::BorderColor,
                                                 krys::move(components->Color), state.Important);

    for (auto longhand : BorderImageShorthand())
    {
      result.AddPropertyForCurrentShorthand(state, longhand, nullptr);
    }

    return true;
  }

  bool ConsumeBorderInlineShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                    PropertyParserResult &result) noexcept
  {
    auto components = ConsumeBorderShorthandComponents(tokens, state);
    if (!components)
    {
      return false;
    }

    result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::BorderInlineWidth,
                                                 krys::move(components->Width), state.Important);
    result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::BorderInlineStyle,
                                                 krys::move(components->Style), state.Important);
    result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::BorderInlineColor,
                                                 krys::move(components->Color), state.Important);

    return true;
  }

  bool ConsumeBorderImageShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                   PropertyParserResult &result) noexcept
  {
    auto components = ConsumeBorderImageComponents(tokens, state);
    if (!components)
    {
      return false;
    }

    AddBorderImageLonghands(state, result, *components,
                            {PropertyId::BorderImageSource, PropertyId::BorderImageSlice,
                             PropertyId::BorderImageWidth, PropertyId::BorderImageOutset,
                             PropertyId::BorderImageRepeat});

    return true;
  }

  bool ConsumeBorderBlockShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                   PropertyParserResult &result) noexcept
  {
    auto components = ConsumeBorderShorthandComponents(tokens, state);
    if (!components)
    {
      return false;
    }

    result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::BorderBlockWidth,
                                                 krys::move(components->Width), state.Important);
    result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::BorderBlockStyle,
                                                 krys::move(components->Style), state.Important);
    result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::BorderBlockColor,
                                                 krys::move(components->Color), state.Important);
    return true;
  }

  bool ConsumeBorderRadiusShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                    PropertyParserResult &result) noexcept
  {
    auto borderRadius = ConsumeUnresolvedBorderRadius(tokens, state);
    if (!borderRadius.has_value())
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(
      state, PropertyId::BorderTopLeftRadius,
      TypedValue<css::specified::BorderRadius::Corner>::Create(borderRadius->TopLeft()));
    result.AddPropertyForCurrentShorthand(
      state, PropertyId::BorderTopRightRadius,
      TypedValue<css::specified::BorderRadius::Corner>::Create(borderRadius->TopRight()));
    result.AddPropertyForCurrentShorthand(
      state, PropertyId::BorderBottomRightRadius,
      TypedValue<css::specified::BorderRadius::Corner>::Create(borderRadius->BottomRight()));
    result.AddPropertyForCurrentShorthand(
      state, PropertyId::BorderBottomLeftRadius,
      TypedValue<css::specified::BorderRadius::Corner>::Create(borderRadius->BottomLeft()));

    return true;
  }
}

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeCornerShapeValue(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::CornerShapeValue;
    using css::specified::SuperellipseFunction;
    if (tokens.Peek().FunctionId() == ValueId::Superellipse)
    {
      auto args = ConsumeFunction(tokens);
      auto parameter =
        MetaConsumer<keywords::Infinity, css::specified::Number<NonNegative>>::Consume(args, state);
      if (!parameter || !args.IsAtEnd())
      {
        return nullptr;
      }
      return krys::SwitchOn(
        *parameter, [](const auto &value) -> RefPtr<Value>
        { return TypedValue<CornerShapeValue>::Create(SuperellipseFunction {.Parameters = {value}}); });
    }

    auto shape = MetaConsumer<keywords::Round, keywords::Scoop, keywords::Bevel, keywords::Notch,
                              keywords::Straight, keywords::Squircle>::Consume(tokens, state);
    return shape ? krys::SwitchOn(*shape, [](auto keyword) -> RefPtr<Value>
                                  { return TypedValue<CornerShapeValue>::Create(keyword); })
                 : nullptr;
  }
}
