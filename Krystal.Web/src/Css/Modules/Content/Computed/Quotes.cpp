/*
 * Copyright (C) 2011 Nokia Inc. All rights reserved.
 * Copyright (C) 2012 Google Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Content/Computed/Quotes.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  namespace
  {
    KRYS_NODISCARD const CSSOMString &EmptyString() noexcept
    {
      static const CSSOMString empty;
      return empty;
    }
  }

  const CSSOMString &Quotes::OpenQuote(unsigned index) const noexcept
  {
    return krys::SwitchOn(
      _value,
      [&](const Data &data) -> const CSSOMString &
      {
        auto i = index * 2;

        if (i < data.size())
        {
          return data[i];
        }
        return data[data.size() - 2];
      },
      [&](const auto &) -> const CSSOMString & { return EmptyString(); });
  }

  const CSSOMString &Quotes::CloseQuote(unsigned index) const noexcept
  {
    return krys::SwitchOn(
      _value,
      [&](const Data &data) -> const CSSOMString &
      {
        auto i = (index * 2) + 1;

        if (i < data.size())
        {
          return data[i];
        }
        return data[data.size() - 1];
      },
      [&](const auto &) -> const CSSOMString & { return EmptyString(); });
  }

  // MARK: - Conversion
}

namespace krys::web::style
{
  css::computed::Quotes
    CSSValueConversion<css::computed::Quotes>::operator()(BuilderState &state,
                                                          const css::Value &value) noexcept
  {
    if (auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      switch (primitiveValue->ValueId())
      {
        case css::ValueId::Auto: return css::keywords::Auto {};
        case css::ValueId::None: return css::keywords::None {};
        default:                 break;
      }

      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Auto {};
    }

    auto list = RequiredListDowncast<css::ValueList, css::PrimitiveValue, 2>(state, value);
    if (!list)
    {
      return css::keywords::Auto {};
    }

    if (list->size() % 2 != 0)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Auto {};
    }

    return css::computed::Quotes::Data(
      std::from_range,
      *list | std::views::transform([](const css::PrimitiveValue &item) { return item.StringValue(); }));
  }
}
