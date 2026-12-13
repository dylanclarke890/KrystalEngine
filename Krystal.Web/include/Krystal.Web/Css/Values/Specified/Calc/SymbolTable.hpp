/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"
#include <algorithm>
#include <initializer_list>
#include <tuple>

namespace krys::web::css
{
  /// @brief The symbols a calc() may reference, and the unit each one resolves to.
  class AllowedSymbols
  {
    using AllowedSymbolsList = SmallList<Tuple<KeywordId, UnitType>, 4uz>;

  private:
    AllowedSymbolsList _table;

  public:
    AllowedSymbols() noexcept = default;

    AllowedSymbols(AllowedSymbolsList &&mappings) noexcept : _table(krys::move(mappings))
    {
    }

    AllowedSymbols &operator=(const AllowedSymbols &) noexcept = default;

    AllowedSymbols(const AllowedSymbols &) noexcept = default;

    AllowedSymbols &operator=(AllowedSymbols &&) noexcept = default;

    AllowedSymbols(AllowedSymbols &&) noexcept = default;

    KRYS_NODISCARD Maybe<UnitType> Get(KeywordId id) const noexcept
    {
      auto it = std::ranges::find_if(_table, [id](const auto &pair) { return std::get<0>(pair) == id; });
      if (it != _table.end())
      {
        return std::get<1>(*it);
      }

      return null;
    }

    KRYS_NODISCARD bool Contains(KeywordId id) const noexcept
    {
      return Get(id).has_value();
    }
  };

  /// @brief Values for the symbols (e.g. the channel keywords of relative colours) a calc() may reference.
  class SymbolTable
  {
  public:
    struct Entry
    {
      UnitType Unit;
      double Value;
    };

  private:
    // A relative colour has at most four channel keywords, so a linear search is enough.
    SmallList<Tuple<KeywordId, Entry>, 4uz> _table;

  public:
    SymbolTable() noexcept = default;

    SymbolTable(std::initializer_list<Tuple<KeywordId, UnitType, double>> initializer)
    {
      for (const auto &[id, unit, value] : initializer)
      {
        _table.emplace_back(id, Entry {unit, value});
      }
    }

    KRYS_NODISCARD Maybe<Entry> Get(KeywordId id) const noexcept
    {
      auto it = std::ranges::find_if(_table, [id](const auto &pair) { return std::get<0>(pair) == id; });
      if (it != _table.end())
      {
        return std::get<1>(*it);
      }

      return null;
    }

    KRYS_NODISCARD bool Contains(KeywordId id) const noexcept
    {
      return Get(id).has_value();
    }
  };
}
