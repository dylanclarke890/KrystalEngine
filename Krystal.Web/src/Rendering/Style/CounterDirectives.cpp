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

#include "Krystal.Web/Rendering/Style/CounterDirectives.hpp"
#include <algorithm>

namespace krys::web
{
  CounterDirectives CounterDirectiveLists::DirectivesFor(CSSOMStringView name) const noexcept
  {
    auto valueIn = [&](const List<CounterDirective> &list) -> Maybe<int32>
    {
      auto it = std::ranges::find_if(list, [&](const CounterDirective &directive)
                                     { return directive.Name.View() == name; });
      if (it == list.end())
      {
        return null;
      }
      return it->Value;
    };
    return {.ResetValue = valueIn(Reset), .IncrementValue = valueIn(Increment), .SetValue = valueIn(Set)};
  }

  List<CSSOMStringAtom> CounterDirectiveLists::CounterNames() const noexcept
  {
    List<CSSOMStringAtom> names;
    for (const auto *list : {&Reset, &Increment, &Set})
    {
      for (const auto &directive : *list)
      {
        if (!std::ranges::contains(names, directive.Name))
        {
          names.push_back(directive.Name);
        }
      }
    }
    return names;
  }
}
