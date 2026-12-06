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
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Rendering/Style/GridArea.hpp"

namespace krys::web::css::specified
{
  // Parsed representation of the `<string>+` of <'grid-template-areas'>.
  struct GridNamedAreaMap
  {
    using MapType = HashMap<CSSOMString, GridArea>;

    MapType Map;
    size_t RowCount {0};
    size_t ColumnCount {0};

    KRYS_NODISCARD bool operator==(const GridNamedAreaMap &) const noexcept = default;
  };

  // A single `<string>` of <'grid-template-areas'>.
  using GridNamedAreaMapRow = SmallList<CSSOMString, 8>;

  // Adds a row to a `GridNamedAreaMap`. Returns `true` on success, `false` on failure.
  KRYS_NODISCARD bool AddRow(GridNamedAreaMap &gridAreaMap, const GridNamedAreaMapRow &row) noexcept;

#pragma region Serialisation

#pragma endregion
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::GridNamedAreaMap>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::GridNamedAreaMap &value) noexcept;
  };

  /// @brief Area names hold no `Value`s.
  /// @brief Depends on no computed style.
  template <>
  struct ComputedStyleDependenciesCollector<specified::GridNamedAreaMap>
  {
    void operator()(ComputedStyleDependencies &, const specified::GridNamedAreaMap &) noexcept
    {
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::GridNamedAreaMap>
  {
    KRYS_NODISCARD constexpr IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &,
                                                        const specified::GridNamedAreaMap &) noexcept
    {
      return IterationStatus::Continue;
    }
  };
}
