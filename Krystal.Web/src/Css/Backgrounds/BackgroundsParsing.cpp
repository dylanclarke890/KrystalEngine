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

#include "Krystal.Web/Css/Backgrounds/BackgroundsParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundAttachment.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundClip.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundOrigin.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/RepeatStyle.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/Types/BackgroundPosition.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Compositing/Specified/MixBlendMode.hpp"
#include "Krystal.Web/Css/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Masking/Specified/MaskClip.hpp"
#include "Krystal.Web/Css/Masking/Specified/MaskComposite.hpp"
#include "Krystal.Web/Css/Masking/Specified/MaskMode.hpp"
#include "Krystal.Web/Css/Masking/Specified/MaskSize.hpp"
#include "Krystal.Web/Css/Properties/ShorthandParsing.hpp"
#include "Krystal.Web/Css/Properties/ShorthandResult.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeBackgroundShorthand(TokenRange &tokens, PropertyParserState &state,
                                  const PropertyShorthand &shorthand, ShorthandResult &result) noexcept
  {
    krys_debug_assert(shorthand.Id() == state.CurrentProperty);

    // The box of the layer's origin, which is also its clip when that's left out.
    Maybe<specified::VisualBox> origin;
    // The layer's clip, whose `border-area` makes its origin the border box when that's left out.
    Maybe<specified::BackgroundClip> clip;
    auto ConsumeBackgroundComponent = [&](PropertyId property) -> Maybe<Property>
    {
      switch (property)
      {
        // background-*
        case PropertyId::BackgroundClip:
        {
          clip = Parse<specified::BackgroundClip>(tokens, state);
          return CreateItemProperty(property, clip);
        }
        case PropertyId::BackgroundBlendMode:
        {
          // @grammar <'background-blend-mode'> = <'mix-blend-mode'>#
          return CreateItemProperty(property, Parse<specified::MixBlendMode>(tokens, state));
        }
        case PropertyId::BackgroundAttachment:
        {
          return CreateItemProperty(property, Parse<specified::BackgroundAttachment>(tokens, state));
        }
        case PropertyId::BackgroundOrigin:
        {
          origin = Parse<specified::VisualBox>(tokens, state);
          return CreateItemProperty(property, origin);
        }
        case PropertyId::BackgroundImage:
        {
          return CreateItemProperty(property, Parse<specified::ImageOrNone>(tokens, state));
        }
        case PropertyId::BackgroundRepeat:
        {
          return CreateItemProperty(property, Parse<specified::RepeatStyle>(tokens, state));
        }
        case PropertyId::BackgroundPositionX:
        {
          return CreateItemProperty(property, Parse<specified::PositionX>(tokens, state));
        }
        case PropertyId::BackgroundPositionY:
        {
          return CreateItemProperty(property, Parse<specified::PositionY>(tokens, state));
        }
        case PropertyId::BackgroundSize:
        {
          return CreateItemProperty(property, Parse<specified::BackgroundSize>(tokens, state));
        }
        case PropertyId::BackgroundColor:
        {
          return Property::Create(property, Parse<specified::Color>(tokens, state));
        }

        // mask-*
        case PropertyId::MaskComposite:
        {
          return CreateItemProperty(property, Parse<specified::MaskComposite>(tokens, state));
        }
        case PropertyId::MaskOrigin:
        {
          origin = Parse<specified::VisualBox>(tokens, state);
          return CreateItemProperty(property, origin);
        }
        case PropertyId::MaskClip:
        {
          return CreateItemProperty(property, Parse<specified::MaskClip>(tokens, state));
        }
        case PropertyId::MaskImage:
        {
          return CreateItemProperty(property, Parse<specified::ImageOrNone>(tokens, state));
        }
        case PropertyId::MaskMode:
        {
          return CreateItemProperty(property, Parse<specified::MaskMode>(tokens, state));
        }
        case PropertyId::MaskRepeat:
        {
          return CreateItemProperty(property, Parse<specified::RepeatStyle>(tokens, state));
        }
        case PropertyId::MaskSize:
        {
          return CreateItemProperty(property, Parse<specified::MaskSize>(tokens, state));
        }

        // -webkit-mask-*
        case PropertyId::InternalMaskPositionX:
        {
          return CreateItemProperty(property, Parse<specified::PositionX>(tokens, state));
        }
        case PropertyId::InternalMaskPositionY:
        {
          return CreateItemProperty(property, Parse<specified::PositionY>(tokens, state));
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
      origin = null;
      clip = null;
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
            // FIXME: mask-position is <position>#, so the mask shorthand shouldn't take <position-three>.
            auto position = Parse<specified::BackgroundPosition>(tokens, state);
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

            value = CreateItemProperty(property, Parse<specified::BackgroundSize>(tokens, state));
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

            value = CreateItemProperty(property, Parse<specified::MaskSize>(tokens, state));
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
            if (property == PropertyId::BackgroundClip)
            {
              const auto *area = clip ? std::get_if<specified::BorderAreaOrText>(&*clip) : nullptr;
              clipIsBorderArea = area && area->Get<keywords::BorderArea>();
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
          auto clipFromOrigin =
            property == PropertyId::BackgroundClip
              ? CreateItemProperty(property, Maybe {specified::BackgroundClip {*origin}})
              : krys::SwitchOn(*origin, [&](auto box)
                               { return CreateItemProperty(property, Maybe {specified::MaskClip {box}}); });
          AppendItems(longhands[i], krys::move(*clipFromOrigin));
          continue;
        }

        if (clipIsBorderArea && (property == PropertyId::BackgroundOrigin) && !parsedLonghand[i])
        {
          AppendItems(
            longhands[i],
            *CreateItemProperty(property, Maybe {specified::BackgroundOrigin {keywords::BorderBox {}}}));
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
      result.Add(shorthandProperties[i], krys::move(longhands[i]));
    }

    return true;
  }

  bool ConsumeBackgroundPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                          const PropertyShorthand &shorthand,
                                          ShorthandResult &result) noexcept
  {
    krys_debug_assert(shorthand.Id() == state.CurrentProperty);

    CommaSeparated<SmallList<specified::PositionX, 0>> x;
    CommaSeparated<SmallList<specified::PositionY, 0>> y;
    do
    {
      auto position = Parse<specified::BackgroundPosition>(tokens, state);
      if (!position)
      {
        return false;
      }

      auto [positionX, positionY] = Split(krys::move(*position));
      x->push_back(krys::move(positionX));
      y->push_back(krys::move(positionY));
    } while (ConsumeComma(tokens));

    auto longhands = shorthand.Properties();
    result.Add(longhands[0], krys::move(x));
    result.Add(longhands[1], krys::move(y));

    return true;
  }
}
