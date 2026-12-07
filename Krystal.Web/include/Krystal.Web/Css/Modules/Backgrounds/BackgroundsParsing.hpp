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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/FillBox.hpp"

namespace krys::web::css::specified
{
  struct BackgroundSize;
  struct RepeatStyle;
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
    // MARK: - Background Size

    // <bg-size> = [ <length-percentage [0,∞]> | auto ]{1,2} | cover | contain
    // https://drafts.csswg.org/css-backgrounds/#background-size
    KRYS_NODISCARD Maybe<css::specified::BackgroundSize>
      ConsumeSingleBackgroundSize(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <single-mask-size> = <bg-size>
    // https://drafts.csswg.org/css-masking-1/#the-mask-size
    KRYS_NODISCARD Maybe<css::specified::BackgroundSize>
      ConsumeSingleMaskSize(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: - Background Repeat

    // <repeat-style> = repeat-x | repeat-y | [repeat | space | round | no-repeat]{1,2}
    // https://drafts.csswg.org/css-backgrounds/#typedef-repeat-style
    KRYS_NODISCARD Maybe<css::specified::RepeatStyle> ConsumeRepeatStyle(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept;

    /// @brief Parses the `background` shorthand into its longhands.
    // https://drafts.csswg.org/css-backgrounds-4/#propdef-background
    KRYS_NODISCARD bool ConsumeBackgroundShorthand(TokenRange &tokens, PropertyParserState &state,
                                                   const PropertyShorthand &shorthand,
                                                   PropertyParserResult &result) noexcept;

    /// @brief Parses the `background-position` shorthand into its longhands.
    // https://drafts.csswg.org/css-backgrounds-4/#propdef-background-position
    KRYS_NODISCARD bool ConsumeBackgroundPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                                           const PropertyShorthand &shorthand,
                                                           PropertyParserResult &result) noexcept;
  }
}

namespace krys::web::css::parse_property
{
  // <single-background-origin>, <single-mask-origin> = <visual-box>
  // https://drafts.csswg.org/css-backgrounds-3/#background-origin
  KRYS_NODISCARD Maybe<css::specified::FillBox> ConsumeFillBoxOrigin(TokenRange &tokens,
                                                                     PropertyParserState &state) noexcept;

  // <single-background-clip> = <visual-box> | border-area | text
  // https://drafts.csswg.org/css-backgrounds-4/#background-clip
  KRYS_NODISCARD Maybe<css::specified::FillBox>
    ConsumeSingleBackgroundClip(TokenRange &tokens, PropertyParserState &state) noexcept;

  // <single-mask-clip> = <visual-box> | no-clip
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-clip
  KRYS_NODISCARD Maybe<css::specified::FillBox> ConsumeSingleMaskClip(TokenRange &tokens,
                                                                      PropertyParserState &state) noexcept;
}
