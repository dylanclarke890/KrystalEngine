/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Color/ColorInterpolationMethodParsing.hpp"
#include "Krystal.Colour/ColourInterpolationMethod.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Ident.hpp"

namespace krys::web::css::parse_property
{
  // MARK: - color-mix()

  KRYS_NODISCARD static Maybe<HueInterpolationMethod>
    ConsumeHueInterpolationMethod(TokenRange &tokens) noexcept
  {
    auto method = [&]() -> Maybe<HueInterpolationMethod>
    {
      switch (tokens.Peek().KeywordId())
      {
        case KeywordId::Shorter:
        {
          return HueInterpolationMethod::Shorter;
        }
        case KeywordId::Longer:
        {
          return HueInterpolationMethod::Longer;
        }
        case KeywordId::Increasing:
        {
          return HueInterpolationMethod::Increasing;
        }
        case KeywordId::Decreasing:
        {
          return HueInterpolationMethod::Decreasing;
        }
        default:
        {
          return null;
        }
      }
    }();

    if (method)
    {
      tokens.DiscardIncludingWhitespace();
    }

    return method;
  }

  Maybe<ColourInterpolationMethod> ConsumeColorInterpolationMethod(TokenRange &tokens,
                                                                   PropertyParserState &) noexcept
  {
    // @grammar <rectangular-color-space> = srgb | srgb-linear | display-p3 | a98-rgb | prophoto-rgb | rec2020 | lab | oklab | xyz | xyz-d50 | xyz-d65
    // @grammar <polar-color-space> = hsl | hwb | lch | oklch
    // @grammar <hue-interpolation-method> = [ shorter | longer | increasing | decreasing ] hue
    // @grammar <color-interpolation-method> = in [ <rectangular-color-space> | <polar-color-space> <hue-interpolation-method>? ]

    krys_debug_assert(tokens.Peek().KeywordId() == KeywordId::In);
    tokens.DiscardIncludingWhitespace();

    auto consumePolarColorSpace = [](TokenRange &tokens,
                                     auto colorInterpolationMethod) -> Maybe<ColourInterpolationMethod>
    {
      // Consume the color space identifier.
      tokens.DiscardIncludingWhitespace();

      // <hue-interpolation-method> is optional, so if it is not provided, we just use the default value
      // specified in the passed in 'colorInterpolationMethod' parameter.
      auto hueInterpolationMethod = ConsumeHueInterpolationMethod(tokens);
      if (!hueInterpolationMethod)
      {
        return ColourInterpolationMethod {colorInterpolationMethod, AlphaPremultiplication::Premultiplied};
      }

      // If the hue-interpolation-method was provided it must be followed immediately by the 'hue' identifier.
      if (!ConsumeIdent<KeywordId::Hue>(tokens))
      {
        return null;
      }

      colorInterpolationMethod.HueInterpolationMethod = *hueInterpolationMethod;

      return ColourInterpolationMethod {colorInterpolationMethod, AlphaPremultiplication::Premultiplied};
    };

    auto consumeRectangularColorSpace = [](TokenRange &tokens,
                                           auto colorInterpolationMethod) -> Maybe<ColourInterpolationMethod>
    {
      // Consume the color space identifier.
      tokens.DiscardIncludingWhitespace();

      return ColourInterpolationMethod {colorInterpolationMethod, AlphaPremultiplication::Premultiplied};
    };

    switch (tokens.Peek().KeywordId())
    {
      case KeywordId::Hsl:
      {
        return consumePolarColorSpace(tokens, ColourInterpolationMethod::HSL {});
      }
      case KeywordId::Hwb:
      {
        return consumePolarColorSpace(tokens, ColourInterpolationMethod::HWB {});
      }
      case KeywordId::Lch:
      {
        return consumePolarColorSpace(tokens, ColourInterpolationMethod::LCH {});
      }
      case KeywordId::Lab:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::Lab {});
      }
      case KeywordId::Oklch:
      {
        return consumePolarColorSpace(tokens, ColourInterpolationMethod::OKLCH {});
      }
      case KeywordId::Oklab:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::OKLab {});
      }
      case KeywordId::SRGB:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::SRGB {});
      }
      case KeywordId::SrgbLinear:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::SRGBLinear {});
      }
      case KeywordId::DisplayP3:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::DisplayP3 {});
      }
      case KeywordId::DisplayP3Linear:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::DisplayP3Linear {});
      }
      case KeywordId::A98Rgb:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::A98RGB {});
      }
      case KeywordId::ProphotoRgb:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::ProPhotoRGB {});
      }
      case KeywordId::Rec2020:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::Rec2020 {});
      }
      case KeywordId::XyzD50:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::XYZD50 {});
      }
      case KeywordId::Xyz:
      case KeywordId::XyzD65:
      {
        return consumeRectangularColorSpace(tokens, ColourInterpolationMethod::XYZD65 {});
      }
      default:
      {
        return null;
      }
    }
  }
}
