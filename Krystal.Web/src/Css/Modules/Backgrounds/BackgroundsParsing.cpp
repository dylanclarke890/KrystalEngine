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
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundAttachment.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/FillBox.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/RepeatStyle.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Compositing/Specified/BackgroundBlendMode.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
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
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/TreeParser.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValueListBuilder.hpp"

namespace krys::web::css::parse_property
{
  // MARK: - Background Size

  template <PropertyId property>
  KRYS_NODISCARD static RefPtr<Value> ConsumeBackgroundSize(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    // <bg-size> = [ <length-percentage [0,∞]> | auto ]{1,2} | cover | contain
    // https://drafts.csswg.org/css-backgrounds/#propdef-background-size

    using css::specified::BackgroundSize;
    using css::specified::BackgroundSizeLength;
    if (ConsumeIdentRaw<ValueId::Cover>(tokens))
    {
      return TypedValue<BackgroundSize>::Create(BackgroundSize {keywords::Cover {}});
    }
    if (ConsumeIdentRaw<ValueId::Contain>(tokens))
    {
      return TypedValue<BackgroundSize>::Create(BackgroundSize {keywords::Contain {}});
    }

    using Consumer = MetaConsumer<keywords::Auto, css::specified::LengthPercentage<NonNegative>>;
    auto width = Consumer::Consume(tokens, state);
    if (!width)
    {
      return nullptr;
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
    return TypedValue<BackgroundSize>::Create(BackgroundSize {krys::move(lengths)});
  }

  RefPtr<Value> ConsumeSingleBackgroundSize(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <single-background-size> = <bg-size>
    // https://drafts.csswg.org/css-backgrounds/#background-size

    return ConsumeBackgroundSize<PropertyId::BackgroundSize>(tokens, state);
  }

  RefPtr<Value> ConsumeSingleMaskSize(TokenRange &tokens, PropertyParserState &state) noexcept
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

  RefPtr<Value> ConsumeRepeatStyle(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <repeat-style> = repeat-x | repeat-y | <repetition>{1,2}
    // https://drafts.csswg.org/css-backgrounds/#typedef-repeat-style
    using css::specified::RepeatStyle;
    using css::specified::Repetition;

    if (ConsumeIdentRaw<ValueId::RepeatX>(tokens))
    {
      return TypedValue<RepeatStyle>::Create(
        RepeatStyle {.Values {Repetition {keywords::Repeat {}}, Repetition {keywords::NoRepeat {}}}});
    }

    if (ConsumeIdentRaw<ValueId::RepeatY>(tokens))
    {
      return TypedValue<RepeatStyle>::Create(
        RepeatStyle {.Values {Repetition {keywords::NoRepeat {}}, Repetition {keywords::Repeat {}}}});
    }

    auto x = ConsumeRepetition(tokens);
    if (!x)
    {
      return nullptr;
    }
    auto y = ConsumeRepetition(tokens);
    return TypedValue<RepeatStyle>::Create(RepeatStyle {.Values {*x, y ? *y : *x}});
  }

  namespace
  {
    /// @brief One of the boxes @p Keywords, as a fill box.
    template <typename... Keywords>
    KRYS_NODISCARD RefPtr<Value> ConsumeFillBox(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      using css::specified::FillBox;
      auto box = MetaConsumer<Keywords...>::Consume(tokens, state);
      return box ? krys::SwitchOn(*box, [](auto keyword) -> RefPtr<Value>
                                  { return TypedValue<FillBox>::Create(FillBox {keyword}); })
                 : nullptr;
    }
  }

  RefPtr<Value> ConsumeFillBoxOrigin(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeFillBox<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox>(tokens, state);
  }

  RefPtr<Value> ConsumeSingleBackgroundClip(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeFillBox<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox,
                          keywords::BorderArea, keywords::Text>(tokens, state);
  }

  RefPtr<Value> ConsumeSingleMaskClip(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeFillBox<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox, keywords::NoClip>(
      tokens, state);
  }

  bool ConsumeBackgroundShorthand(TokenRange &tokens, PropertyParserState &state,
                                  const PropertyShorthand &shorthand, PropertyParserResult &result) noexcept
  {
    krys_debug_assert(shorthand.Id() == state.CurrentProperty);

    auto ConsumeBackgroundComponent = [&](PropertyId property) -> RefPtr<Value>
    {
      switch (property)
      {
        // background-*
        case PropertyId::BackgroundClip:
        {
          return ConsumeSingleBackgroundClip(tokens, state);
        }
        case PropertyId::BackgroundBlendMode:
        {
          return ConsumeTypedValue<css::specified::BackgroundBlendMode>(tokens, state);
        }
        case PropertyId::BackgroundAttachment:
        {
          return ConsumeTypedValue<css::specified::BackgroundAttachment>(tokens, state);
        }
        case PropertyId::BackgroundOrigin:
        {
          return ConsumeFillBoxOrigin(tokens, state);
        }
        case PropertyId::BackgroundImage:
        {
          return PropertyParsing::ConsumeSingleBackgroundImage(tokens, state);
        }
        case PropertyId::BackgroundRepeat:
        {
          return PropertyParsing::ConsumeSingleBackgroundRepeat(tokens, state);
        }
        case PropertyId::BackgroundPositionX:
        {
          return PropertyParsing::ConsumeSingleBackgroundPositionX(tokens, state);
        }
        case PropertyId::BackgroundPositionY:
        {
          return PropertyParsing::ConsumeSingleBackgroundPositionY(tokens, state);
        }
        case PropertyId::BackgroundSize:
        {
          return ConsumeSingleBackgroundSize(tokens, state);
        }
        case PropertyId::BackgroundColor:
        {
          return ConsumeColor(tokens, state);
        }

        // mask-*
        case PropertyId::MaskComposite:
        {
          return ConsumeTypedValue<css::specified::MaskComposite>(tokens, state);
        }
        case PropertyId::MaskOrigin:
        {
          return ConsumeFillBoxOrigin(tokens, state);
        }
        case PropertyId::MaskClip:
        {
          return ConsumeSingleMaskClip(tokens, state);
        }
        case PropertyId::MaskImage:
        {
          return PropertyParsing::ConsumeSingleMaskImage(tokens, state);
        }
        case PropertyId::MaskMode:
        {
          return ConsumeTypedValue<css::specified::MaskMode>(tokens, state);
        }
        case PropertyId::MaskRepeat:
        {
          return PropertyParsing::ConsumeSingleMaskRepeat(tokens, state);
        }
        case PropertyId::MaskSize:
        {
          return ConsumeSingleMaskSize(tokens, state);
        }

        // -webkit-mask-*
        case PropertyId::InternalMaskPositionX:
        {
          return PropertyParsing::ConsumeSingleWebkitMaskPositionX(tokens, state);
        }
        case PropertyId::InternalMaskPositionY:
        {
          return PropertyParsing::ConsumeSingleWebkitMaskPositionY(tokens, state);
        }

        default:
        {
          return nullptr;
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

    Array<ValueListBuilder, 10uz> longhands;
    krys_debug_assert(longhandCount <= 10uz);

    do
    {
      bool lastParsedWasPosition = false;
      bool clipIsBorderArea = false;

      Array<bool, 10uz> parsedLonghand = {};
      RefPtr<Value> originValue;
      do
      {
        bool foundProperty = false;
        for (size_t i = 0uz; i < longhandCount; ++i)
        {
          if (parsedLonghand[i])
          {
            continue;
          }

          RefPtr<Value> value;
          RefPtr<Value> valueY;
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
            value = TypedValue<css::specified::PositionX>::Create(krys::move(positionX));
            valueY = TypedValue<css::specified::PositionY>::Create(krys::move(positionY));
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

            value = ConsumeSingleBackgroundSize(tokens, state);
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

            value = ConsumeSingleMaskSize(tokens, state);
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
              originValue = value;
            }
            else if (property == PropertyId::BackgroundClip)
            {
              clipIsBorderArea = value->ValueId() == ValueId::BorderArea;
            }

            parsedLonghand[i] = true;
            foundProperty = true;

            longhands[i].push_back(krys::move(value));
            lastParsedWasPosition = valueY != nullptr;
            if (valueY)
            {
              parsedLonghand[i + 1uz] = true;
              longhands[i + 1uz].push_back(krys::move(valueY));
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
            && originValue)
        {
          longhands[i].push_back(krys::move(originValue));
          continue;
        }

        if (clipIsBorderArea && (property == PropertyId::BackgroundOrigin) && !parsedLonghand[i])
        {
          longhands[i].push_back(TypedValue<css::specified::FillBox>::Create(keywords::BorderBox {}));
          continue;
        }

        if (!parsedLonghand[i])
        {
          longhands[i].push_back(ShareRef(PrimitiveValue::ImplicitInitialValue()));
        }
      }
    } while (ConsumeComma(tokens));

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    for (size_t i = 0uz; i < longhandCount; ++i)
    {
      auto property = shorthandProperties[i];
      if (longhands[i].size() == 1uz)
      {
        result.AddPropertyForCurrentShorthand(state, property, krys::move(longhands[i][0]));
      }
      else
      {
        result.AddPropertyForCurrentShorthand(state, property,
                                              ValueList::CreateCommaSeparated(krys::move(longhands[i])));
      }
    }

    return true;
  }

  bool ConsumeBackgroundPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                          const PropertyShorthand &shorthand,
                                          PropertyParserResult &result) noexcept
  {
    krys_debug_assert(shorthand.Id() == state.CurrentProperty);

    ValueListBuilder x;
    ValueListBuilder y;
    do
    {
      auto position = ConsumeBackgroundPositionUnresolved(tokens, state);
      if (!position)
      {
        return false;
      }

      auto [positionX, positionY] = Split(krys::move(*position));
      x.push_back(TypedValue<css::specified::PositionX>::Create(krys::move(positionX)));
      y.push_back(TypedValue<css::specified::PositionY>::Create(krys::move(positionY)));
    } while (ConsumeComma(tokens));

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    RefPtr<Value> resultX;
    RefPtr<Value> resultY;
    if (x.size() == 1uz)
    {
      resultX = krys::move(x[0]);
      resultY = krys::move(y[0]);
    }
    else
    {
      resultX = ValueList::CreateCommaSeparated(krys::move(x));
      resultY = ValueList::CreateCommaSeparated(krys::move(y));
    }

    auto longhands = shorthand.Properties();
    result.AddPropertyForCurrentShorthand(state, longhands[0], krys::move(resultX));
    result.AddPropertyForCurrentShorthand(state, longhands[1], krys::move(resultY));

    return true;
  }
}
