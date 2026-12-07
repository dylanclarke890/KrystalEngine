/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorType.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ColorOrAuto.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/OpacityValue.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys
{
  class Colour;
}

namespace krys::web::css::specified
{
  class Color;
  struct DynamicRangeLimit;
}

namespace krys::web::css
{
  class TokenRange;

  struct ParserContext;
  struct PlatformColorResolutionState;
  struct PropertyParserState;

  namespace parse_property
  {
    // Options to augment color parsing.
    struct ColorParsingOptions
    {
      EnumSet<ColorType> AllowedColorTypes =
        EnumSet<ColorType> {ColorType::Absolute, ColorType::Current, ColorType::System};
    };

    // MARK: Mode specific color settings.
    KRYS_NODISCARD bool IsColorKeywordAllowed(ValueId id, const ParserContext &context) noexcept;

    // MARK: <color> consuming (unresolved)
    KRYS_NODISCARD Maybe<css::specified::Color>
      ConsumeUnresolvedColor(TokenRange &tokens, PropertyParserState &state,
                             const ColorParsingOptions &options = {}) noexcept;

    /// @brief A `<color>` as a property holds it, with a hex colour as the `rgb()` it serialises as.
    KRYS_NODISCARD Maybe<css::specified::Color>
      ConsumeColor(TokenRange &tokens, PropertyParserState &state,
                   const ColorParsingOptions &options = {}) noexcept;

    // MARK: <color> consuming (raw)
    KRYS_NODISCARD Colour ConsumeColorRaw(TokenRange &tokens, PropertyParserState &state,
                                          const ColorParsingOptions &options,
                                          PlatformColorResolutionState &eagerResolutionState) noexcept;

    // MARK: <color> parsing (raw)

    /// @brief Parse with default options.
    /// @note Callers must include `ColorInlines.hpp` to use this.
    KRYS_NODISCARD Colour ParseColorRaw(CSSOMStringView string, const ParserContext &context) noexcept;

    /// @brief Fast variant to be used when you need to pass parsing options. If the result is invalid,
    /// callers should call `ParseColorRawGeneral()`.
    /// @note Callers must include `ColorInlines.hpp` to use this.
    KRYS_NODISCARD Colour ParseColorRawSimple(CSSOMStringView string, const ParserContext &context) noexcept;

    /// @brief Parse with specific options.
    KRYS_NODISCARD Colour ParseColorRawGeneral(CSSOMStringView string, const ParserContext &context,
                                               const ColorParsingOptions &options,
                                               PlatformColorResolutionState &eagerResolutionState) noexcept;

    // FIXME: All callers are not getting the right Settings, keyword resolution and calc resolution
    // when using this function and should switch to parseColorRaw().
    KRYS_NODISCARD Colour DeprecatedParseColorRawWithoutContext(
      CSSOMStringView string, const ColorParsingOptions &options = {}) noexcept;

    // MARK: <dynamic-range-limit> (unresolved)
    KRYS_NODISCARD Maybe<css::specified::DynamicRangeLimit>
      ConsumeUnresolvedDynamicRangeLimit(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: <dynamic-range-limit> (Value)
    KRYS_NODISCARD Maybe<css::specified::DynamicRangeLimit>
      ConsumeDynamicRangeLimit(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}

namespace krys::web::css::parse_property
{
  // <opacity-value> = <number> | <percentage>
  // https://drafts.csswg.org/css-color-4/#typedef-opacity-opacity-value
  KRYS_NODISCARD Maybe<css::specified::OpacityValue> ConsumeOpacity(TokenRange &tokens,
                                                                    PropertyParserState &state) noexcept;
}

namespace krys::web::css::parse_property
{
  // <'accent-color'>, <'caret-color'> = auto | <color>
  // https://drafts.csswg.org/css-ui-4/#widget-accent
  KRYS_NODISCARD Maybe<css::specified::ColorOrAuto> ConsumeColorOrAuto(TokenRange &tokens,
                                                                       PropertyParserState &state) noexcept;
}
