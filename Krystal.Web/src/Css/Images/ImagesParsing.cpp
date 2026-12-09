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

#include "Krystal.Web/Css/Images/ImagesParsing.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Color/ColorInterpolationMethodParsing.hpp"
#include "Krystal.Web/Css/FilterEffects/FilterEffectsParsing.hpp"
#include "Krystal.Web/Css/Images/Specified/Gradient.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/Indirect.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <tuple>

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static Maybe<css::specified::ImageSetOption>
    ConsumeImageSetOption(TokenRange &tokens, PropertyParserState &state,
                          EnumSet<AllowedImageType> allowedImageTypes) noexcept
  {
    // <image-set-option> = [ <image> | <string> ] [ <resolution> || type(<string>) ]?
    auto source = ConsumeImage(tokens, state, allowedImageTypes);
    if (!source)
    {
      return null;
    }

    Maybe<css::specified::Resolution<>> density;
    Maybe<css::specified::ImageSetTypeFunction> type;
    for (size_t i = 0; i < 2 && !tokens.IsAtEnd(); ++i)
    {
      if (!density)
      {
        if (auto resolution = Parse<css::specified::Resolution<>>(tokens, state))
        {
          density = krys::move(*resolution);
          continue;
        }
      }
      if (!type)
      {
        if (auto typeFunction = Parse<css::specified::ImageSetTypeFunction>(tokens, state))
        {
          type = krys::move(*typeFunction);
          continue;
        }
      }
      break;
    }

    if (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Comma)
    {
      return null;
    }

    return css::specified::ImageSetOption {
      .Source = krys::move(*source),
      .Density = density.value_or(css::specified::Resolution<> {css::ResolutionUnit::X, 1.0}),
      .Type = krys::move(type)};
  }

  KRYS_NODISCARD static Maybe<css::specified::Image>
    ConsumeImageSet(TokenRange &args, PropertyParserState &state,
                    EnumSet<AllowedImageType> allowedImageTypes) noexcept
  {
    // <image-set()> = image-set( <image-set-option># )
    css::specified::ImageSet imageSet;
    do
    {
      auto option = ConsumeImageSetOption(args, state, allowedImageTypes);
      if (!option)
      {
        return null;
      }

      imageSet.Options->push_back(krys::move(*option));
    } while (ConsumeComma(args));

    return css::specified::Image {css::Indirect<css::specified::ImageSetFunction> {
      css::specified::ImageSetFunction {krys::move(imageSet)}}};
  }

  Maybe<css::specified::Image> ConsumeImage(TokenRange &tokens, PropertyParserState &state,
                                            EnumSet<AllowedImageType> allowedImageTypes) noexcept
  {
    if (tokens.Peek().Type() == TokenType::String
        && allowedImageTypes.contains(AllowedImageType::RawStringAsUrl))
    {
      auto imageUrl =
        css::specified::CompleteUrl(CSSOMString(tokens.Peek().IdentCodePoints()), state.Context);
      if (!imageUrl)
      {
        return null;
      }

      tokens.DiscardIncludingWhitespace();
      return css::specified::Image {
        css::specified::ImageUrl {.Location = krys::move(*imageUrl), .InitiatorType = {}}};
    }

    if (allowedImageTypes.contains(AllowedImageType::GeneratedImage))
    {
      if (auto gradient = Parse<css::specified::Gradient>(tokens, state))
      {
        return css::specified::Image {krys::move(*gradient)};
      }
      if (auto crossFade = Parse<css::specified::CrossFadeFunction>(tokens, state))
      {
        return css::specified::Image {
          css::Indirect<css::specified::CrossFadeFunction> {krys::move(*crossFade)}};
      }
      if (auto filter = Parse<css::specified::FilterImageFunction>(tokens, state))
      {
        return css::specified::Image {
          css::Indirect<css::specified::FilterImageFunction> {krys::move(*filter)}};
      }
    }

    if (allowedImageTypes.contains(AllowedImageType::ImageSet)
        && tokens.Peek().FunctionId() == ValueId::ImageSet)
    {
      auto copy = tokens;
      auto args = ConsumeFunction(copy);
      // An image-set() can't hold another, but can hold a string as a url().
      auto imageSet = ConsumeImageSet(
        args, state, (allowedImageTypes | AllowedImageType::RawStringAsUrl) - AllowedImageType::ImageSet);
      if (!imageSet || !args.IsAtEnd())
      {
        return null;
      }
      tokens = copy;
      return imageSet;
    }

    if (allowedImageTypes.contains(AllowedImageType::UrlFunction))
    {
      if (auto imageUrl = ConsumeUrl(
            tokens, state,
            AllowedUrlModifiers {AllowedUrlModifier::CrossOrigin, AllowedUrlModifier::ReferrerPolicy}))
      {
        return css::specified::Image {
          css::specified::ImageUrl {.Location = krys::move(*imageUrl), .InitiatorType = {}}};
      }
    }

    return null;
  }
}
