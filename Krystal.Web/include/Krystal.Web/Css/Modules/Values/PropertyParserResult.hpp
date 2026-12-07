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

#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/IsImplicit.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/IsImportant.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css
{
  /// @brief Represents the result of parsing a CSS property.
  struct PropertyParserResult
  {
    ParsedPropertyList &ParsedProperties;

    void AddProperty(Property property) noexcept;

    /// @brief Adds a declaration of @p longhand with @p property's value, or its implicit initial value if
    /// that's null.
    void AddProperty(PropertyParserState &state, PropertyId longhand, PropertyId currentShorthand,
                     Maybe<Property> property, IsImportant important,
                     IsImplicit implicit = IsImplicit::No) noexcept;

    /// @brief As above, with the shorthand being parsed.
    void AddPropertyForCurrentShorthand(PropertyParserState &state, PropertyId longhand,
                                        Maybe<Property> property,
                                        IsImplicit implicit = IsImplicit::No) noexcept;

    /// @brief As above, with @p value of @p longhand's specified type.
    template <typename T>
    requires(!SameType<T, Property>)
    void AddPropertyForCurrentShorthand(PropertyParserState &state, PropertyId longhand, Maybe<T> value,
                                        IsImplicit implicit = IsImplicit::No) noexcept
    {
      AddPropertyForCurrentShorthand(state, longhand, Property::Create(longhand, krys::move(value)),
                                     implicit);
    }

    template <typename T>
    requires(!ConvertibleTo<T, Maybe<Property>>)
    void AddPropertyForCurrentShorthand(PropertyParserState &state, PropertyId longhand, T value,
                                        IsImplicit implicit = IsImplicit::No) noexcept
    {
      AddPropertyForCurrentShorthand(state, longhand, Maybe<Property> {Property(longhand, krys::move(value))},
                                     implicit);
    }

    /// @brief Adds a declaration of each of @p shorthand's longhands, which share a specified type, with @p
    /// property's value, or their implicit initial values if that's null.
    void AddPropertyForAllLonghandsOfShorthand(PropertyParserState &state, PropertyId shorthand,
                                               const Maybe<Property> &property, IsImportant important,
                                               IsImplicit implicit = IsImplicit::No) noexcept;

    /// @brief Adds a declaration of each of @p shorthand's longhands with @p value, which any property
    /// takes: a CSS-wide keyword or a pending substitution.
    template <typename T>
    void AddPropertyForAllLonghandsOfShorthand(PropertyParserState &state, PropertyId shorthand,
                                               const T &value, IsImportant important,
                                               IsImplicit implicit = IsImplicit::No) noexcept
    {
      for (auto longhand : ShorthandForProperty(shorthand))
      {
        AddProperty(state, longhand, shorthand, Property(longhand, value), important, implicit);
      }
    }

    template <typename T>
    void AddPropertyForAllLonghandsOfCurrentShorthand(PropertyParserState &state, const T &value,
                                                      IsImplicit implicit = IsImplicit::No) noexcept
    {
      AddPropertyForAllLonghandsOfShorthand(state, state.CurrentProperty, value, state.Important, implicit);
    }
  };
}
