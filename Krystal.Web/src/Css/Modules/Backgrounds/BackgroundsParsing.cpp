/*
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/Backgrounds/BackgroundsParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundAttachment.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/FillBox.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/RepeatStyle.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Compositing/Specified/BackgroundBlendMode.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/MaskLayerKeywords.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Position.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Specified.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/TreeParser.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"

namespace krys::web::css::parse_property
{
  // MARK: - Background Size

  template <PropertyId property>
  KRYS_NODISCARD static Maybe<css::specified::BackgroundSize>
    ConsumeBackgroundSize(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <bg-size> = [ <length-percentage [0,∞]> | auto ]{1,2} | cover | contain
    // https://drafts.csswg.org/css-backgrounds/#propdef-background-size

    using css::specified::BackgroundSize;
    using css::specified::BackgroundSizeLength;
    if (ConsumeIdentRaw<ValueId::Cover>(tokens))
    {
      return BackgroundSize {keywords::Cover {}};
    }
    if (ConsumeIdentRaw<ValueId::Contain>(tokens))
    {
      return BackgroundSize {keywords::Contain {}};
    }

    using Consumer = MetaConsumer<keywords::Auto, css::specified::LengthPercentage<NonNegative>>;
    auto width = Consumer::Consume(tokens, state);
    if (!width)
    {
      return null;
    }

    css::specified::BackgroundSizeLengths lengths {.Width = krys::move(*width)};
    bool widthIsAuto = krys::HoldsAlternative<keywords::Auto>(lengths.Width);
    if (auto height = Consumer::Consume(tokens, state))
    {
      // `auto auto` is `auto`.
      if (!widthIsAuto || !krys::HoldsAlternative<keywords::Auto>(*height))
      {
        lengths.Height = krys::move(*height);
      }
    }
    else if constexpr (property == PropertyId::BackgroundSize)
    {
      // background-size gives the height after a lone length.
      if (!widthIsAuto)
      {
        lengths.Height = BackgroundSizeLength {keywords::Auto {}};
      }
    }
    return BackgroundSize {krys::move(lengths)};
  }

  Maybe<css::specified::BackgroundSize> ConsumeSingleBackgroundSize(TokenRange &tokens,
                                                                    PropertyParserState &state) noexcept
  {
    // <single-background-size> = <bg-size>
    // https://drafts.csswg.org/css-backgrounds/#background-size

    return ConsumeBackgroundSize<PropertyId::BackgroundSize>(tokens, state);
  }

  Maybe<css::specified::BackgroundSize> ConsumeSingleMaskSize(TokenRange &tokens,
                                                              PropertyParserState &state) noexcept
  {
    // <single-mask-size> = <bg-size>
    // https://drafts.csswg.org/css-masking-1/#the-mask-size

    return ConsumeBackgroundSize<PropertyId::MaskSize>(tokens, state);
  }

  // MARK: - Background Repeat

  /// @brief A `<repetition>`, if the next token is one.
  KRYS_NODISCARD static Maybe<css::specified::Repetition> ConsumeRepetition(TokenRange &tokens) noexcept
  {
    // <repetition> = repeat | space | round | no-repeat
    // https://drafts.csswg.org/css-backgrounds-4/#typedef-repetition
    auto keyword =
      ConsumeIdentRaw<ValueId::Repeat, ValueId::NoRepeat, ValueId::Round, ValueId::Space>(tokens);
    if (!keyword)
    {
      return null;
    }
    switch (*keyword)
    {
      case ValueId::Repeat:   return css::specified::Repetition {keywords::Repeat {}};
      case ValueId::NoRepeat: return css::specified::Repetition {keywords::NoRepeat {}};
      case ValueId::Round:    return css::specified::Repetition {keywords::Round {}};
      default:                return css::specified::Repetition {keywords::Space {}};
    }
  }

  Maybe<css::specified::RepeatStyle> ConsumeRepeatStyle(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <repeat-style> = repeat-x | repeat-y | <repetition>{1,2}
    // https://drafts.csswg.org/css-backgrounds/#typedef-repeat-style
    using css::specified::RepeatStyle;
    using css::specified::Repetition;

    if (ConsumeIdentRaw<ValueId::RepeatX>(tokens))
    {
      return RepeatStyle {.Values {Repetition {keywords::Repeat {}}, Repetition {keywords::NoRepeat {}}}};
    }

    if (ConsumeIdentRaw<ValueId::RepeatY>(tokens))
    {
      return RepeatStyle {.Values {Repetition {keywords::NoRepeat {}}, Repetition {keywords::Repeat {}}}};
    }

    auto x = ConsumeRepetition(tokens);
    if (!x)
    {
      return null;
    }
    auto y = ConsumeRepetition(tokens);
    return RepeatStyle {.Values {*x, y ? *y : *x}};
  }

  namespace
  {
    /// @brief One of the boxes @p Keywords, as a fill box.
    template <typename... Keywords>
    KRYS_NODISCARD Maybe<css::specified::FillBox> ConsumeFillBox(TokenRange &tokens,
                                                                 PropertyParserState &state) noexcept
    {
      using css::specified::FillBox;
      auto box = MetaConsumer<Keywords...>::Consume(tokens, state);
      return box ? krys::SwitchOn(*box, [](auto keyword) -> Maybe<FillBox> { return FillBox {keyword}; })
                 : null;
    }
  }

  Maybe<css::specified::FillBox> ConsumeFillBoxOrigin(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeFillBox<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox>(tokens, state);
  }

  Maybe<css::specified::FillBox> ConsumeSingleBackgroundClip(TokenRange &tokens,
                                                             PropertyParserState &state) noexcept
  {
    return ConsumeFillBox<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox,
                          keywords::BorderArea, keywords::Text>(tokens, state);
  }

  Maybe<css::specified::FillBox> ConsumeSingleMaskClip(TokenRange &tokens,
                                                       PropertyParserState &state) noexcept
  {
    return ConsumeFillBox<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox, keywords::NoClip>(
      tokens, state);
  }

  bool ConsumeBackgroundShorthand(TokenRange &tokens, PropertyParserState &state,
                                  const PropertyShorthand &shorthand, PropertyParserResult &result) noexcept
  {
    krys_debug_assert(shorthand.Id() == state.CurrentProperty);

    auto ConsumeBackgroundComponent = [&](PropertyId property) -> Maybe<Property>
    {
      switch (property)
      {
        // background-*
        case PropertyId::BackgroundClip:
        {
          return CreateItemProperty(property, ConsumeSingleBackgroundClip(tokens, state));
        }
        case PropertyId::BackgroundBlendMode:
        {
          return CreateItemProperty(property,
                                    ConsumeSpecified<css::specified::BackgroundBlendMode>(tokens, state));
        }
        case PropertyId::BackgroundAttachment:
        {
          return CreateItemProperty(property,
                                    ConsumeSpecified<css::specified::BackgroundAttachment>(tokens, state));
        }
        case PropertyId::BackgroundOrigin:
        {
          return CreateItemProperty(property, ConsumeFillBoxOrigin(tokens, state));
        }
        case PropertyId::BackgroundImage:
        {
          return CreateItemProperty(property, ConsumeImageOrNone(tokens, state));
        }
        case PropertyId::BackgroundRepeat:
        {
          return CreateItemProperty(property, ConsumeRepeatStyle(tokens, state));
        }
        case PropertyId::BackgroundPositionX:
        {
          return CreateItemProperty(property, ConsumePositionX(tokens, state));
        }
        case PropertyId::BackgroundPositionY:
        {
          return CreateItemProperty(property, ConsumePositionY(tokens, state));
        }
        case PropertyId::BackgroundSize:
        {
          return CreateItemProperty(property, ConsumeSingleBackgroundSize(tokens, state));
        }
        case PropertyId::BackgroundColor:
        {
          return Property::Create(property, ConsumeColor(tokens, state));
        }

        // mask-*
        case PropertyId::MaskComposite:
        {
          return CreateItemProperty(property, ConsumeSpecified<css::specified::MaskComposite>(tokens, state));
        }
        case PropertyId::MaskOrigin:
        {
          return CreateItemProperty(property, ConsumeFillBoxOrigin(tokens, state));
        }
        case PropertyId::MaskClip:
        {
          return CreateItemProperty(property, ConsumeSingleMaskClip(tokens, state));
        }
        case PropertyId::MaskImage:
        {
          return CreateItemProperty(property, ConsumeImageOrNone(tokens, state));
        }
        case PropertyId::MaskMode:
        {
          return CreateItemProperty(property, ConsumeSpecified<css::specified::MaskMode>(tokens, state));
        }
        case PropertyId::MaskRepeat:
        {
          return CreateItemProperty(property, ConsumeRepeatStyle(tokens, state));
        }
        case PropertyId::MaskSize:
        {
          return CreateItemProperty(property, ConsumeSingleMaskSize(tokens, state));
        }

        // -webkit-mask-*
        case PropertyId::InternalMaskPositionX:
        {
          return CreateItemProperty(property, ConsumePositionX(tokens, state));
        }
        case PropertyId::InternalMaskPositionY:
        {
          return CreateItemProperty(property, ConsumePositionY(tokens, state));
        }

        default:
        {
          return null;
        }
      };
    };

    auto shorthandProperties = shorthand.Properties();
    size_t longhandCount = shorthand.Size();

    // mask resets mask-border properties outside of this method.
    if (shorthand.Id() == PropertyId::Mask)
    {
      longhandCount -= MaskBorderShorthand().Size();
    }

    Array<Maybe<Property>, 10uz> longhands;
    krys_debug_assert(longhandCount <= 10uz);

    do
    {
      bool lastParsedWasPosition = false;
      bool clipIsBorderArea = false;

      Array<bool, 10uz> parsedLonghand = {};
      Maybe<Property> origin;
      do
      {
        bool foundProperty = false;
        for (size_t i = 0uz; i < longhandCount; ++i)
        {
          if (parsedLonghand[i])
          {
            continue;
          }

          Maybe<Property> value;
          Maybe<Property> valueY;
          PropertyId property = shorthandProperties[i];

          if (property == PropertyId::BackgroundPositionX || property == PropertyId::InternalMaskPositionX)
          {
            // Note: This assumes y properties (for example background-position-y) follow the x properties
            // in the shorthand array.
            auto position = ConsumeBackgroundPositionUnresolved(tokens, state);
            if (!position)
            {
              continue;
            }

            auto [positionX, positionY] = Split(krys::move(*position));
            value = CreateItemProperty(property, Maybe {krys::move(positionX)});
            valueY = CreateItemProperty(shorthandProperties[i + 1uz], Maybe {krys::move(positionY)});
          }
          else if (property == PropertyId::BackgroundSize)
          {
            if (!ConsumeSlash(tokens))
            {
              continue;
            }

            if (!lastParsedWasPosition)
            {
              return false;
            }

            value = CreateItemProperty(property, ConsumeSingleBackgroundSize(tokens, state));
            if (!value)
            {
              return false;
            }
          }
          else if (property == PropertyId::MaskSize)
          {
            if (!ConsumeSlash(tokens))
            {
              continue;
            }

            if (!lastParsedWasPosition)
            {
              return false;
            }

            value = CreateItemProperty(property, ConsumeSingleMaskSize(tokens, state));
            if (!value)
            {
              return false;
            }
          }
          else if (property == PropertyId::BackgroundPositionY
                   || property == PropertyId::InternalMaskPositionY)
          {
            continue;
          }
          else
          {
            value = ConsumeBackgroundComponent(property);
          }
          if (value)
          {
            if (property == PropertyId::BackgroundOrigin || property == PropertyId::MaskOrigin)
            {
              origin = value;
            }
            else if (property == PropertyId::BackgroundClip)
            {
              clipIsBorderArea = value->ValueId() == ValueId::BorderArea;
            }

            parsedLonghand[i] = true;
            foundProperty = true;

            AppendItems(longhands[i], krys::move(*value));
            lastParsedWasPosition = valueY.has_value();
            if (valueY)
            {
              parsedLonghand[i + 1uz] = true;
              AppendItems(longhands[i + 1uz], krys::move(*valueY));
            }
          }
        }

        if (!foundProperty)
        {
          return false;
        }
      } while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Comma);

      for (size_t i = 0uz; i < longhandCount; ++i)
      {
        auto property = shorthandProperties[i];
        if (property == PropertyId::BackgroundColor && !tokens.IsAtEnd())
        {
          if (parsedLonghand[i])
          {
            return false; // Colors are only allowed in the last layer.
          }
          continue;
        }

        if ((property == PropertyId::BackgroundClip || property == PropertyId::MaskClip) && !parsedLonghand[i]
            && origin)
        {
          AppendItems(longhands[i], origin->WithId(property));
          continue;
        }

        if (clipIsBorderArea && (property == PropertyId::BackgroundOrigin) && !parsedLonghand[i])
        {
          AppendItems(longhands[i], *CreateItemProperty(
                                      property, Maybe {css::specified::FillBox {keywords::BorderBox {}}}));
          continue;
        }

        // The colour isn't a list, and gets its initial value below.
        if (!parsedLonghand[i] && property != PropertyId::BackgroundColor)
        {
          AppendItems(longhands[i], CreateInitialItemProperty(property));
        }
      }
    } while (ConsumeComma(tokens));

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    for (size_t i = 0uz; i < longhandCount; ++i)
    {
      result.AddPropertyForCurrentShorthand(state, shorthandProperties[i], krys::move(longhands[i]));
    }

    return true;
  }

  bool ConsumeBackgroundPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                          const PropertyShorthand &shorthand,
                                          PropertyParserResult &result) noexcept
  {
    krys_debug_assert(shorthand.Id() == state.CurrentProperty);

    CommaSeparatedList<css::specified::PositionX> x;
    CommaSeparatedList<css::specified::PositionY> y;
    do
    {
      auto position = ConsumeBackgroundPositionUnresolved(tokens, state);
      if (!position)
      {
        return false;
      }

      auto [positionX, positionY] = Split(krys::move(*position));
      x.Value.push_back(krys::move(positionX));
      y.Value.push_back(krys::move(positionY));
    } while (ConsumeComma(tokens));

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    auto longhands = shorthand.Properties();
    result.AddPropertyForCurrentShorthand(state, longhands[0], krys::move(x));
    result.AddPropertyForCurrentShorthand(state, longhands[1], krys::move(y));

    return true;
  }
}
