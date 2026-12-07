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

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridLine.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  struct GridAutoFlow;
  struct GridTemplateAreas;

  using GridNamedAreaMapRow = SmallList<CSSOMString, 8>;
}

namespace krys::web::css
{
  class PropertyShorthand;
  struct PropertyParserResult;
  struct PropertyParserState;
  class TokenRange;

  namespace parse_property
  {
    // https://drafts.csswg.org/css-grid/

    enum class AllowEmpty : bool
    {
      No,
      Yes,
    };

    // Parses a single <string> token from a <'grid-template-areas'> production.
    KRYS_NODISCARD Maybe<css::specified::GridNamedAreaMapRow>
      ConsumeUnresolvedGridTemplateAreasRow(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::GridLineNames>
      ConsumeGridLineNames(TokenRange &tokens, PropertyParserState &state,
                           AllowEmpty allowEmpty = AllowEmpty::No) noexcept;

    KRYS_NODISCARD Maybe<css::specified::GridLine> ConsumeGridLine(TokenRange &tokens,
                                                                   PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::GridTrackSize>
      ConsumeGridTrackSize(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief Parses a `grid-auto-columns` or `grid-auto-rows` value.
    KRYS_NODISCARD Maybe<css::specified::GridTrackSizes>
      ConsumeGridAutoTracks(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::GridTemplateList>
      ConsumeGridTemplatesRowsOrColumns(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::GridTemplateAreas>
      ConsumeGridTemplateAreas(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::GridAutoFlow>
      ConsumeGridAutoFlow(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief Parses the `grid-row` or `grid-column` shorthand into its longhands.
    // https://drafts.csswg.org/css-grid-2/#propdef-grid-row
    // https://drafts.csswg.org/css-grid-2/#propdef-grid-column
    KRYS_NODISCARD bool ConsumeGridItemPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                                         const PropertyShorthand &shorthand,
                                                         PropertyParserResult &result) noexcept;

    /// @brief Parses the `grid-template` shorthand into its longhands.
    // https://drafts.csswg.org/css-grid-2/#propdef-grid-template
    KRYS_NODISCARD bool ConsumeGridTemplateShorthand(TokenRange &tokens, PropertyParserState &state,
                                                     const PropertyShorthand &shorthand,
                                                     PropertyParserResult &result) noexcept;

    /// @brief Parses the `grid` shorthand into its longhands.
    // https://drafts.csswg.org/css-grid-2/#propdef-grid
    KRYS_NODISCARD bool ConsumeGridShorthand(TokenRange &tokens, PropertyParserState &state,
                                             const PropertyShorthand &shorthand,
                                             PropertyParserResult &result) noexcept;

    /// @brief Parses the `grid-area` shorthand into its longhands.
    // https://drafts.csswg.org/css-grid-2/#propdef-grid-area
    KRYS_NODISCARD bool ConsumeGridAreaShorthand(TokenRange &tokens, PropertyParserState &state,
                                                 const PropertyShorthand &shorthand,
                                                 PropertyParserResult &result) noexcept;
  }
}
