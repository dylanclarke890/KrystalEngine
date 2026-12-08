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

#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/CSSOM/IsImplicit.hpp"
#include "Krystal.Web/Css/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css
{
  /// @brief Takes the longhands that a shorthand's value sets.
  struct PropertyParserResult
  {
    ParsedPropertyList &ParsedProperties;

    /// @brief What's being parsed, whose property is the shorthand.
    const PropertyParserState &State;

    /// @brief Adds a declaration of @p longhand with @p property's value, or its implicit initial value if
    /// that's null.
    void Add(PropertyId longhand, Maybe<Property> property, IsImplicit implicit = IsImplicit::No) noexcept;

    /// @brief As above, with @p value of @p longhand's specified type.
    template <typename T>
    requires(!SameType<T, Property>)
    void Add(PropertyId longhand, Maybe<T> value, IsImplicit implicit = IsImplicit::No) noexcept
    {
      Add(longhand, Property::Create(longhand, krys::move(value)), implicit);
    }

    template <typename T>
    requires(!ConvertibleTo<T, Maybe<Property>>)
    void Add(PropertyId longhand, T value, IsImplicit implicit = IsImplicit::No) noexcept
    {
      Add(longhand, Maybe<Property> {Property(longhand, krys::move(value))}, implicit);
    }

    /// @brief Adds a declaration of each of the shorthand's longhands with @p value, which any property
    /// takes: a CSS-wide keyword or a pending substitution.
    template <typename T>
    void AddToAllLonghands(const T &value) noexcept
    {
      for (auto longhand : ShorthandForProperty(State.CurrentProperty))
      {
        Add(longhand, value);
      }
    }

    /// @brief Adds a declaration of each longhand of @p shorthand, such as `border-width` in `border`. They
    /// share a specified type, and get @p property's value, or their implicit initial values if that's null.
    void AddLonghandsOf(PropertyId shorthand, const Maybe<Property> &property) noexcept;

  private:
    void AddFromShorthand(PropertyId shorthand, PropertyId longhand, Maybe<Property> property,
                          IsImplicit implicit) noexcept;
  };
}
