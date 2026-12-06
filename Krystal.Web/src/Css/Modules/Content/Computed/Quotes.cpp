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
#include "Krystal.Web/Css/Modules/Content/Specified/Quotes.hpp"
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
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::Quotes>>(state, value);
    if (!typed)
    {
      return css::keywords::Auto {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](const css::SpaceSeparatedList<css::specified::QuotePair> &pairs) -> css::computed::Quotes
      {
        List<CSSOMString> strings;
        for (const auto &pair : pairs)
        {
          strings.push_back(pair.Open);
          strings.push_back(pair.Close);
        }
        return css::computed::Quotes::Data(std::from_range, strings);
      },
      [](auto keyword) -> css::computed::Quotes { return keyword; });
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::Quotes>::operator()(css::ValuePool &, const RenderStyle &,
                                                        const css::computed::Quotes &value) noexcept
  {
    using css::specified::Quotes;
    auto specified = value.SwitchOn(
      [](const css::computed::Quotes::Data &strings) -> Quotes
      {
        css::SpaceSeparatedList<css::specified::QuotePair> pairs;
        Maybe<CSSOMString> open;
        for (const auto &string : strings)
        {
          if (!open)
          {
            open = string;
            continue;
          }
          pairs.Value.push_back({.Open = krys::move(*open), .Close = string});
          open = null;
        }
        return {krys::move(pairs)};
      },
      [](auto keyword) -> Quotes { return {keyword}; });
    return css::TypedValue<Quotes>::Create(krys::move(specified));
  }
}
