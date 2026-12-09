// Copyright 2015 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2022 Apple Inc. All rights reserved.
// Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//    * Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
//    * Neither the name of Google Inc. nor the names of its
// contributors may be used to endorse or promote products derived from
// this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css
{
  class PropertyShorthand;
  class TokenRange;

  struct PropertyParserState;
  struct ShorthandResult;

  enum class PropertyId : uint16;

  /// @brief The parsers of shorthands whose values are only those of their longhands. `css-properties.json`
  /// names them as `shorthand-pattern`. The rest is for those whose longhands are lists, such as
  /// `background`.
  namespace parse_property
  {
    /// @brief Each longhand at most once and in any order, such as `border-top`.
    KRYS_NODISCARD bool ConsumeStandardSpaceSeparatedShorthand(TokenRange &tokens, PropertyParserState &state,
                                                               const PropertyShorthand &shorthand,
                                                               ShorthandResult &result) noexcept;

    /// @brief One or two values, such as `margin-inline`. One is for both longhands.
    KRYS_NODISCARD bool ConsumeCoalescingPairShorthand(TokenRange &tokens, PropertyParserState &state,
                                                       const PropertyShorthand &shorthand,
                                                       ShorthandResult &result) noexcept;

    /// @brief One to four values, such as `margin`. A side left out is the same as its opposite, or the top.
    KRYS_NODISCARD bool ConsumeCoalescingQuadShorthand(TokenRange &tokens, PropertyParserState &state,
                                                       const PropertyShorthand &shorthand,
                                                       ShorthandResult &result) noexcept;

    /// @brief A declaration of list-valued longhand @p property with the one item, or null if there isn't
    /// one.
    template <typename T>
    KRYS_NODISCARD Maybe<Property> CreateItemProperty(PropertyId property, Maybe<T> item) noexcept
    {
      if (!item)
      {
        return null;
      }
      CommaSeparated<SmallList<T, 0>> list;
      list->push_back(krys::move(*item));
      return Property(property, krys::move(list));
    }

    /// @brief The declaration of list-valued longhand @p property for a layer that leaves it out: its initial
    /// value, as one item.
    KRYS_NODISCARD Property CreateInitialItemProperty(PropertyId property) noexcept;

    /// @brief Adds the items of @p item to @p list, or starts it with them.
    void AppendItems(Maybe<Property> &list, Property item) noexcept;
  }
}
