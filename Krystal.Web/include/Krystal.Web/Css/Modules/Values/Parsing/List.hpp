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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include <limits>

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;

  enum class PropertyId : uint16;

  namespace parse_property
  {
    /// @brief The comma-separated list of what @p consumer gives, a `Maybe` of each item, or null if it's not
    /// one.
    template <typename TConsumer, typename... Args>
    KRYS_NODISCARD auto ConsumeCommaSeparatedList(
      TokenRange &tokens, TConsumer consumer,
      // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): context, passed to each item.
      Args &&...args) noexcept
    {
      using List = CommaSeparatedList<typename decltype(std::invoke(consumer, tokens, args...))::value_type>;
      List list;
      do
      {
        auto item = std::invoke(consumer, tokens, args...);
        if (!item)
        {
          return Maybe<List> {};
        }
        list.Value.push_back(krys::move(*item));
      } while (ConsumeComma(tokens));
      return Maybe<List> {krys::move(list)};
    }

    /// @brief The comma-separated list of what the parser @p Consumer gives, for a list-valued property.
    template <auto Consumer>
    KRYS_NODISCARD auto ConsumeListOf(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      return ConsumeCommaSeparatedList(tokens, Consumer, state);
    }

    /// @brief A declaration of list-valued longhand @p property with the one item, or null if there isn't
    /// one.
    template <typename T>
    KRYS_NODISCARD Maybe<Property> CreateItemProperty(PropertyId property, Maybe<T> item) noexcept
    {
      if (!item)
      {
        return null;
      }
      CommaSeparatedList<T> list;
      list.Value.push_back(krys::move(*item));
      return Property(property, krys::move(list));
    }

    /// @brief The declaration of list-valued longhand @p property for a layer that leaves it out: its initial
    /// value, as one item.
    KRYS_NODISCARD Property CreateInitialItemProperty(PropertyId property) noexcept;

    /// @brief Adds the items of @p item to @p list, or starts it with them.
    void AppendItems(Maybe<Property> &list, Property item) noexcept;
  }
}
