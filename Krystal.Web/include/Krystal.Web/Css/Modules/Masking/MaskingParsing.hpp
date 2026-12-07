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

#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/GeometryBox.hpp"

namespace krys::web::css::specified
{
  struct Clip;
  struct ClipPath;
}

namespace krys::web::css
{
  class PropertyShorthand;
  struct PropertyParserResult;
  struct PropertyParserState;
  class TokenRange;
  class Value;

  namespace parse_property
  {
    // <'clip'> = <rect()> | auto
    // https://drafts.csswg.org/css-masking-1/#propdef-clip
    KRYS_NODISCARD Maybe<css::specified::Clip> ConsumeClip(TokenRange &tokens,
                                                           PropertyParserState &state) noexcept;

    // <geometry-box> = <shape-box> | fill-box | stroke-box | view-box
    // https://drafts.csswg.org/css-masking-1/#typedef-geometry-box
    KRYS_NODISCARD Maybe<css::specified::GeometryBox> ConsumeGeometryBox(TokenRange &tokens) noexcept;

    // <'clip-path'> = none | <clip-source> | [ <basic-shape> || <geometry-box> ]
    // https://drafts.csswg.org/css-masking-1/#propdef-clip-path
    KRYS_NODISCARD Maybe<css::specified::ClipPath> ConsumeClipPath(TokenRange &tokens,
                                                                   PropertyParserState &state) noexcept;

    /// @brief Parses the `mask` shorthand into its longhands.
    // https://drafts.csswg.org/css-masking-1/#propdef-mask
    KRYS_NODISCARD bool ConsumeMaskShorthand(TokenRange &tokens, PropertyParserState &state,
                                             const PropertyShorthand &shorthand,
                                             PropertyParserResult &result) noexcept;

    /// @brief Parses the `mask-position` shorthand into its longhands.
    // https://drafts.csswg.org/css-masking-1/#propdef-mask-position
    KRYS_NODISCARD bool ConsumeMaskPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                                     const PropertyShorthand &shorthand,
                                                     PropertyParserResult &result) noexcept;

    /// @brief Parses the `mask-border` shorthand into its longhands.
    // https://drafts.csswg.org/css-masking-1/#propdef-mask-border
    KRYS_NODISCARD bool ConsumeMaskBorderShorthand(TokenRange &tokens, PropertyParserState &state,
                                                   const PropertyShorthand &shorthand,
                                                   PropertyParserResult &result) noexcept;
  }
}
