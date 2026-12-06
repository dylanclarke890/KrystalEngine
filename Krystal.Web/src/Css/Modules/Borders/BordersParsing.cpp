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
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderRadius.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BoxShadow.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BoxShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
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
#include "Krystal.Web/Css/Values/BorderImageSliceValue.hpp"
#include "Krystal.Web/Css/Values/BorderImageWidthValue.hpp"
#include "Krystal.Web/Css/Values/BoxShadowPropertyValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValuePair.hpp"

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

  // MARK: - Border Image

  RefPtr<Value> ConsumeBorderImageSlice(TokenRange &tokens, PropertyParserState &state,
                                        BorderImageSliceFillDefault defaultFill) noexcept
  {
    // <'border-image-slice'> = [<number [0,∞]> | <percentage [0,∞]>]{1,4} && fill?
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-slice

    bool fill = ConsumeIdentRaw<ValueId::Fill>(tokens).has_value();
    Array<RefPtr<PrimitiveValue>, 4uz> slices;

    for (auto &value : slices)
    {
      value =
        PrimitiveValueResolver<css::specified::Percentage<NonNegative>>::ConsumeAndResolve(tokens, state);
      if (!value)
      {
        value = PrimitiveValueResolver<css::specified::Number<NonNegative>>::ConsumeAndResolve(tokens, state);
      }

      if (!value)
      {
        break;
      }
    }
    if (!slices[0])
    {
      return nullptr;
    }

    if (ConsumeIdent<ValueId::Fill>(tokens))
    {
      if (fill)
      {
        return nullptr;
      }
      fill = true;
    }

    Complete4Sides(slices);

    // NOTE: For backwards compatibility, -webkit-border-image, -webkit-mask-box-image and -webkit-box-reflect
    // set fill unconditionally.
    if (defaultFill == BorderImageSliceFillDefault::Yes)
    {
      fill = true;
    }

    return BorderImageSliceValue::Create(
      {krys::move(slices[0]), krys::move(slices[1]), krys::move(slices[2]), krys::move(slices[3])}, fill);
  }

  RefPtr<Value> ConsumeBorderImageWidth(TokenRange &tokens, PropertyParserState &state,
                                        BorderImageWidthOverridesWidthForLength overridesWidth) noexcept
  {
    // <'border-image-width'> = [ <length-percentage [0,∞]> | <number [0,∞]> | auto ]{1,4}
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-width

    Array<RefPtr<PrimitiveValue>, 4> widths;

    bool hasLength = false;
    for (auto &value : widths)
    {
      value = PrimitiveValueResolver<css::specified::Number<NonNegative>>::ConsumeAndResolve(tokens, state);
      if (value)
      {
        continue;
      }

      // FIXME: Figure out and document why overrideParserMode is explicitly set to HTMLStandardMode here or
      // remove the special case.
      // FIXME: As this falls into the "<length> ambiguous with <number>" case, this should probably be
      // `.unitlessZeroLength = UnitlessZeroQuirk::Forbid` in case the order of checks ever changes.
      if (auto numericValue =
            PrimitiveValueResolver<css::specified::LengthPercentage<NonNegative>>::ConsumeAndResolve(
              tokens, state, {.OverrideParserMode = ParserMode::HTMLStandard}))
      {
        if (numericValue->IsLength())
        {
          hasLength = true;
        }

        value = numericValue;
        continue;
      }

      value = ConsumeIdent<ValueId::Auto>(tokens);
      if (!value)
      {
        break;
      }
    }

    if (!widths[0])
    {
      return nullptr;
    }

    Complete4Sides(widths);

    return BorderImageWidthValue::Create(
      {krys::move(widths[0]), krys::move(widths[1]), krys::move(widths[2]), krys::move(widths[3])},
      overridesWidth == BorderImageWidthOverridesWidthForLength::Yes && hasLength);
  }

  Maybe<css::specified::BorderImageComponents>
    ConsumeBorderImageComponents(TokenRange &tokens, PropertyParserState &state,
                                 BorderImageSliceFillDefault defaultFill,
                                 BorderImageWidthOverridesWidthForLength overridesWidth) noexcept
  {
    // <'border-image'> = <'border-image-source'>
    //                 || <'border-image-slice'> [ / <'border-image-width'> | / <'border-image-width'>? /
    //                 <'border-image-outset'> ]?
    //                 || <'border-image-repeat'>
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image

    css::specified::BorderImageComponents components;

    do
    {
      if (!components.Source)
      {
        components.Source = ConsumeImageOrNone(tokens, state);
        if (components.Source)
        {
          continue;
        }
      }
      if (!components.Repeat)
      {
        components.Repeat = PropertyParsing::ConsumeBorderImageRepeat(tokens);
        if (components.Repeat)
        {
          continue;
        }
      }
      if (!components.Slice)
      {
        components.Slice = ConsumeBorderImageSlice(tokens, state, defaultFill);
        if (components.Slice)
        {
          krys_debug_assert(!components.Width && !components.Outset);
          if (ConsumeSlash(tokens))
          {
            components.Width = ConsumeBorderImageWidth(tokens, state, overridesWidth);
            if (ConsumeSlash(tokens))
            {
              components.Outset = PropertyParsing::ConsumeBorderImageOutset(tokens, state);
              if (!components.Outset)
              {
                return {};
              }
            }
            else if (!components.Width)
            {
              return {};
            }
          }
        }
        else
        {
          return {};
        }
      }
      else
      {
        return {};
      }
    } while (!tokens.IsAtEnd());

    return components;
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
      return BoxShadowPropertyValue::Create({krys::move(*property)});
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

    result.AddPropertyForCurrentShorthand(state, PropertyId::BorderImageSource,
                                          krys::move(components->Source));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BorderImageSlice, krys::move(components->Slice));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BorderImageWidth, krys::move(components->Width));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BorderImageOutset,
                                          krys::move(components->Outset));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BorderImageRepeat,
                                          krys::move(components->Repeat));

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

    result.AddPropertyForCurrentShorthand(state, PropertyId::BorderTopLeftRadius,
                                          CreateValue(state.Pool, borderRadius->TopLeft()));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BorderTopRightRadius,
                                          CreateValue(state.Pool, borderRadius->TopRight()));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BorderBottomRightRadius,
                                          CreateValue(state.Pool, borderRadius->BottomRight()));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BorderBottomLeftRadius,
                                          CreateValue(state.Pool, borderRadius->BottomLeft()));

    return true;
  }
}
