/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"

namespace krys::web::css::specified
{
  struct GridLineNames;
}

namespace krys::web::css
{
  using GridNamedAreaMapRow = SmallList<CSSOMString, 8>;

  class PropertyShorthand;
  struct PropertyParserState;
  struct ShorthandResult;
  class TokenRange;

  namespace parse_property
  {
    // https://drafts.csswg.org/css-grid/

    // The <custom-ident> of a line, which excludes `auto` and `span`.
    KRYS_NODISCARD Maybe<CustomIdentifier> ConsumeGridLineName(TokenRange &tokens,
                                                               PropertyParserState &state) noexcept;

    /// @brief The names of a line, if there are any: `[]` is skipped.
    KRYS_NODISCARD Maybe<css::specified::GridLineNames>
      ConsumeNonEmptyLineNames(TokenRange &tokens, PropertyParserState &state) noexcept;

    // Parses a single <string> token from a <'grid-template-areas'> production.
    KRYS_NODISCARD Maybe<css::GridNamedAreaMapRow> ConsumeGridTemplateAreasRow(TokenRange &tokens) noexcept;

    /// @brief Parses the `grid-row` or `grid-column` shorthand into its longhands.
    // https://drafts.csswg.org/css-grid-2/#propdef-grid-row
    // https://drafts.csswg.org/css-grid-2/#propdef-grid-column
    KRYS_NODISCARD bool ConsumeGridItemPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                                         const PropertyShorthand &shorthand,
                                                         ShorthandResult &result) noexcept;

    /// @brief Parses the `grid-template` shorthand into its longhands.
    // https://drafts.csswg.org/css-grid-2/#propdef-grid-template
    KRYS_NODISCARD bool ConsumeGridTemplateShorthand(TokenRange &tokens, PropertyParserState &state,
                                                     const PropertyShorthand &shorthand,
                                                     ShorthandResult &result) noexcept;

    /// @brief Parses the `grid` shorthand into its longhands.
    // https://drafts.csswg.org/css-grid-2/#propdef-grid
    KRYS_NODISCARD bool ConsumeGridShorthand(TokenRange &tokens, PropertyParserState &state,
                                             const PropertyShorthand &shorthand,
                                             ShorthandResult &result) noexcept;

    /// @brief Parses the `grid-area` shorthand into its longhands.
    // https://drafts.csswg.org/css-grid-2/#propdef-grid-area
    KRYS_NODISCARD bool ConsumeGridAreaShorthand(TokenRange &tokens, PropertyParserState &state,
                                                 const PropertyShorthand &shorthand,
                                                 ShorthandResult &result) noexcept;
  }
}
