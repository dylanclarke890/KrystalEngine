/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include <variant>

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;
}

namespace krys::web::css::specified::detail
{
  /// @brief A keyword or an offset in a position, before it's known which axis it's for.
  using PositionComponent =
    Variant<keywords::Left, keywords::Right, keywords::XStart, keywords::XEnd, keywords::Top,
            keywords::Bottom, keywords::YStart, keywords::YEnd, keywords::Center, LengthPercentage<>>;

  using PositionComponents = SmallList<PositionComponent, 4uz>;

  /// @brief @p component as a @p T, which holds some of its alternatives, or null if it isn't one of them.
  template <typename T>
  KRYS_NODISCARD Maybe<T> ComponentAs(const auto &component) noexcept
  {
    return krys::SwitchOn(component,
                          [](const auto &value) -> Maybe<T>
                          {
                            if constexpr (requires { T {value}; })
                            {
                              return T {value};
                            }
                            else
                            {
                              return null;
                            }
                          });
  }

  /// @brief @p edge and @p offset as a @p T, such as `left 10px`, or null if they aren't one.
  template <typename T>
  KRYS_NODISCARD Maybe<T> OffsetFromEdge(const PositionComponent &edge,
                                         const PositionComponent &offset) noexcept
  {
    auto keyword = ComponentAs<typename T::Edge>(edge);
    const auto *length = std::get_if<LengthPercentage<>>(&offset);
    if (!keyword || !length)
    {
      return null;
    }
    return T {*keyword, *length};
  }

  /// @brief Up to @p maximum keywords and offsets from @p tokens.
  KRYS_NODISCARD PositionComponents ConsumePositionComponents(TokenRange &tokens, PropertyParserState &state,
                                                              size_t maximum) noexcept;

  /// @brief The `<position>` that @p components are, or null if they aren't one.
  KRYS_NODISCARD Maybe<Position> PositionFrom(const PositionComponents &components) noexcept;
}
