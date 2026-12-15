/*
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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Grid/Specified/GridNamedAreaMap.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'grid-template-areas'> = none | <string>+
  /// @see https://drafts.csswg.org/css-grid-2/#propdef-grid-template-areas
  struct GridTemplateAreas
  {
    GridNamedAreaMap Map;

    GridTemplateAreas(keywords::None) noexcept : Map {}
    {
    }

    GridTemplateAreas(const GridNamedAreaMap &map) noexcept : Map {map}
    {
    }

    GridTemplateAreas(GridNamedAreaMap &&map) noexcept : Map {krys::move(map)}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return !Map.RowCount;
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNone())
      {
        return visitor(keywords::None {});
      }

      return visitor(Map);
    }

    /// @brief Row @p row as its string: the names of its cells, an unnamed one as `.`.
    KRYS_NODISCARD CSSOMString StringForRow(size_t row) const noexcept;

    KRYS_NODISCARD bool operator==(const GridTemplateAreas &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  /// @brief As `none` or its map.
  template <>
  struct Shape<specified::GridTemplateAreas> : VariantShape
  {
  };

  template <>
  struct Parse<specified::GridTemplateAreas>
  {
    KRYS_NODISCARD Maybe<specified::GridTemplateAreas> operator()(TokenRange &, PropertyParserState &,
                                                                  const NumberParsingOptions &) noexcept;
  };
}
