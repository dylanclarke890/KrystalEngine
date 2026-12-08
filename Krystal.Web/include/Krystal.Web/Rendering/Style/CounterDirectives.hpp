/*
 * Copyright (C) 2018 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"

namespace krys::web
{
  /// @brief The `counter-reset`, `counter-increment` and `counter-set` values for one counter.
  struct CounterDirectives
  {
    Maybe<int32> ResetValue;
    Maybe<int32> IncrementValue;
    Maybe<int32> SetValue;

    KRYS_NODISCARD constexpr bool operator==(const CounterDirectives &) const noexcept = default;
  };

  /// @brief A counter and the value that a property gives it.
  struct CounterDirective
  {
    CSSOMStringAtom Name;
    int32 Value {0};

    KRYS_NODISCARD bool operator==(const CounterDirective &) const noexcept = default;
  };

  /// @brief The counters of an element's `counter-reset`, `counter-increment` and `counter-set`, in the order
  /// they're written. Each names a counter once.
  struct CounterDirectiveLists
  {
    List<CounterDirective> Reset;
    List<CounterDirective> Increment;
    List<CounterDirective> Set;

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return Reset.empty() && Increment.empty() && Set.empty();
    }

    /// @brief What the properties do to the counter called @p name.
    KRYS_NODISCARD CounterDirectives DirectivesFor(CSSOMStringView name) const noexcept;

    /// @brief The counters that the properties name, once each.
    KRYS_NODISCARD List<CSSOMStringAtom> CounterNames() const noexcept;

    KRYS_NODISCARD bool operator==(const CounterDirectiveLists &) const noexcept = default;
  };
}
