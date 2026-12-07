/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Igalia S.L.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  struct AnchorNames;
  struct NameScope;
  struct PositionAnchor;
  struct PositionArea;
  struct PositionAreaKeywords;
  struct PositionVisibility;
}

namespace krys::web::css
{
  class PropertyShorthand;
  struct PropertyParserResult;
  struct PropertyParserState;
  class TokenRange;

  namespace parse_property
  {
    enum class PositionAreaValueType
    {
      Specified,
      Computed,
    };

    // Take two keywords that make up a <position-area> and return the fewest keywords that
    // serialize the position-area. The minimization done depends on
    // the context where the value is used.
    //
    // For all contexts:
    // * If one keyword is explicit about its axis, and the other keyword is span-all, only keep the first
    // keyword.
    // * If returning a pair of keywords, order the block/X axis keyword before the inline/Y axis keyword.
    //
    // For context where the computed value is used:
    // * If one keyword is explicitly on the block/inline axis, and the other keyword is explicitly on the
    // opposite axis or axisless, remove the explicit-ness. (e.g "block-start inline-end" becomes "start end")
    //
    // Returns null if the keywords aren't valid/compatible. Otherwise, one keyword or two depending on if
    // the keywords can be collapsed.
    KRYS_NODISCARD Maybe<css::specified::PositionAreaKeywords>
      MinimalPositionAreaKeywords(ValueId dimension1, ValueId dimension2,
                                  PositionAreaValueType context) noexcept;

    /// @grammar <'position-area'>
    /// @see https://drafts.csswg.org/css-anchor-position-1/#propdef-position-area
    KRYS_NODISCARD Maybe<css::specified::PositionArea>
      ConsumePositionArea(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief Parses the `position-try` shorthand into its longhands.
    // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-try
    KRYS_NODISCARD bool ConsumePositionTryShorthand(TokenRange &tokens, PropertyParserState &state,
                                                    const PropertyShorthand &shorthand,
                                                    PropertyParserResult &result) noexcept;

    // <'anchor-scope'> = <'timeline-scope'> = none | all | <dashed-ident>#
    // https://drafts.csswg.org/css-anchor-position-1/#propdef-anchor-scope
    KRYS_NODISCARD Maybe<css::specified::NameScope> ConsumeNameScope(TokenRange &tokens,
                                                                     PropertyParserState &state) noexcept;

    // <'anchor-name'> = none | <dashed-ident>#
    // https://drafts.csswg.org/css-anchor-position-1/#propdef-anchor-name
    KRYS_NODISCARD Maybe<css::specified::AnchorNames> ConsumeAnchorName(TokenRange &tokens,
                                                                        PropertyParserState &state) noexcept;

    // <'position-anchor'> = auto | <dashed-ident>
    // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-anchor
    KRYS_NODISCARD Maybe<css::specified::PositionAnchor>
      ConsumePositionAnchor(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}

namespace krys::web::css::parse_property
{
  // <'position-visibility'> = always | [ anchors-valid || anchors-visible || no-overflow ]
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-visibility
  KRYS_NODISCARD Maybe<css::specified::PositionVisibility>
    ConsumePositionVisibility(TokenRange &tokens, PropertyParserState &state) noexcept;
}
