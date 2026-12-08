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

#include "Krystal.Web/Css/Borders/BordersParsing.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderRadius.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyShorthandFunctions.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::parse_property
{
  namespace
  {
    struct BorderShorthandComponents
    {
      Maybe<Property> Width;
      Maybe<Property> Style;
      Maybe<Property> Color;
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

  // MARK: - Border Image

  Maybe<css::specified::BorderImage> ConsumeBorderImageComponents(TokenRange &tokens,
                                                                  PropertyParserState &state) noexcept
  {
    // <'border-image'> = <'border-image-source'>
    //                 || <'border-image-slice'> [ / <'border-image-width'> | / <'border-image-width'>? /
    //                 <'border-image-outset'> ]?
    //                 || <'border-image-repeat'>
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image

    css::specified::BorderImage components;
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
        components.Repeat = Parse<css::specified::BorderImageRepeat>(tokens, state);
        if (components.Repeat)
        {
          continue;
        }
      }
      if (!components.Slice)
      {
        components.Slice = Parse<css::specified::BorderImageSlice>(tokens, state);
        if (components.Slice)
        {
          krys_debug_assert(!components.Width && !components.Outset);
          if (ConsumeSlash(tokens))
          {
            components.Width = Parse<css::specified::BorderImageWidth>(tokens, state);
            if (ConsumeSlash(tokens))
            {
              components.Outset = Parse<css::specified::BorderImageOutset>(tokens, state);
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
  void AddBorderImageLonghands(ShorthandResult &result, const css::specified::BorderImage &components,
                               const Array<PropertyId, 5uz> &longhands) noexcept
  {
    result.Add(longhands[0uz], components.Source);
    result.Add(longhands[1uz], components.Slice);
    result.Add(longhands[2uz], components.Width);
    result.Add(longhands[3uz], components.Outset);
    result.Add(longhands[4uz], components.Repeat);
  }

  // MARK: - Shorthands

  bool ConsumeBorderShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                              ShorthandResult &result) noexcept
  {
    auto components = ConsumeBorderShorthandComponents(tokens, state);
    if (!components)
    {
      return false;
    }

    result.AddLonghandsOf(PropertyId::BorderWidth, krys::move(components->Width));
    result.AddLonghandsOf(PropertyId::BorderStyle, krys::move(components->Style));
    result.AddLonghandsOf(PropertyId::BorderColor, krys::move(components->Color));

    for (auto longhand : BorderImageShorthand())
    {
      result.Add(longhand, null);
    }

    return true;
  }

  bool ConsumeBorderInlineShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                    ShorthandResult &result) noexcept
  {
    auto components = ConsumeBorderShorthandComponents(tokens, state);
    if (!components)
    {
      return false;
    }

    result.AddLonghandsOf(PropertyId::BorderInlineWidth, krys::move(components->Width));
    result.AddLonghandsOf(PropertyId::BorderInlineStyle, krys::move(components->Style));
    result.AddLonghandsOf(PropertyId::BorderInlineColor, krys::move(components->Color));

    return true;
  }

  bool ConsumeBorderImageShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                   ShorthandResult &result) noexcept
  {
    auto components = ConsumeBorderImageComponents(tokens, state);
    if (!components)
    {
      return false;
    }

    AddBorderImageLonghands(result, *components,
                            {PropertyId::BorderImageSource, PropertyId::BorderImageSlice,
                             PropertyId::BorderImageWidth, PropertyId::BorderImageOutset,
                             PropertyId::BorderImageRepeat});

    return true;
  }

  bool ConsumeBorderBlockShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                   ShorthandResult &result) noexcept
  {
    auto components = ConsumeBorderShorthandComponents(tokens, state);
    if (!components)
    {
      return false;
    }

    result.AddLonghandsOf(PropertyId::BorderBlockWidth, krys::move(components->Width));
    result.AddLonghandsOf(PropertyId::BorderBlockStyle, krys::move(components->Style));
    result.AddLonghandsOf(PropertyId::BorderBlockColor, krys::move(components->Color));
    return true;
  }

  bool ConsumeBorderRadiusShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                    ShorthandResult &result) noexcept
  {
    auto borderRadius = Parse<css::specified::BorderRadius>(tokens, state);
    if (!borderRadius || !tokens.IsAtEnd())
    {
      return false;
    }

    result.Add(PropertyId::BorderTopLeftRadius, borderRadius->TopLeft());
    result.Add(PropertyId::BorderTopRightRadius, borderRadius->TopRight());
    result.Add(PropertyId::BorderBottomRightRadius, borderRadius->BottomRight());
    result.Add(PropertyId::BorderBottomLeftRadius, borderRadius->BottomLeft());

    return true;
  }
}
