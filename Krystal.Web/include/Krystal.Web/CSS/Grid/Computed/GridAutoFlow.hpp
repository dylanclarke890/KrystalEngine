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
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct GridAutoFlow;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-grid-1/#grid-auto-flow-property
  struct GridAutoFlow
  {
    enum class Direction : uint8
    {
      Normal,
      Row,
      Column,
    };

    enum class Packing : bool
    {
      Dense,
      Sparse,
    };

    constexpr GridAutoFlow(keywords::Normal) noexcept
    {
    }

    constexpr GridAutoFlow(keywords::Row) noexcept : _direction {static_cast<uint8>(Direction::Row)}
    {
    }

    constexpr GridAutoFlow(keywords::Row, keywords::Dense) noexcept
        : _direction {static_cast<uint8>(Direction::Row)}, _packing {static_cast<uint8>(Packing::Dense)}
    {
    }

    constexpr GridAutoFlow(keywords::Column) noexcept : _direction {static_cast<uint8>(Direction::Column)}
    {
    }

    constexpr GridAutoFlow(keywords::Column, keywords::Dense) noexcept
        : _direction {static_cast<uint8>(Direction::Column)}, _packing {static_cast<uint8>(Packing::Dense)}
    {
    }

    constexpr GridAutoFlow(keywords::Dense) noexcept : _packing {static_cast<uint8>(Packing::Dense)}
    {
    }

    KRYS_NODISCARD constexpr Direction GetDirection() const noexcept
    {
      return static_cast<Direction>(_direction);
    }

    KRYS_NODISCARD constexpr Packing GetPacking() const noexcept
    {
      return static_cast<Packing>(_packing);
    }

    KRYS_NODISCARD constexpr bool IsRow() const noexcept
    {
      return GetDirection() == Direction::Row;
    }

    KRYS_NODISCARD constexpr bool IsColumn() const noexcept
    {
      return GetDirection() == Direction::Column;
    }

    KRYS_NODISCARD constexpr bool IsDense() const noexcept
    {
      return GetPacking() == Packing::Dense;
    }

    KRYS_NODISCARD constexpr bool IsSparse() const noexcept
    {
      return GetPacking() == Packing::Sparse;
    }

    void SetDirection(Direction direction) noexcept
    {
      _direction = static_cast<uint8>(direction);
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...) const;

    KRYS_NODISCARD constexpr bool operator==(const GridAutoFlow &) const noexcept = default;

  private:
    uint8 _direction : 2 {static_cast<uint8>(Direction::Normal)};
    uint8 _packing : 1 {static_cast<uint8>(Packing::Sparse)};
  };

  template <typename... F>
  decltype(auto) GridAutoFlow::SwitchOn(F &&...f) const
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    switch (GetDirection())
    {
      case Direction::Column:
        switch (GetPacking())
        {
          case Packing::Dense:
            return visitor(css::CreateSpaceSeparated(keywords::Column {}, keywords::Dense {}));
          case Packing::Sparse: return visitor(keywords::Column {});
        }
      case Direction::Row:
        switch (GetPacking())
        {
          case Packing::Dense:
            return visitor(css::CreateSpaceSeparated(keywords::Row {}, keywords::Dense {}));
          case Packing::Sparse: return visitor(keywords::Row {});
        }
      case Direction::Normal:
        switch (GetPacking())
        {
          case Packing::Dense:  return visitor(keywords::Dense {});
          case Packing::Sparse: return visitor(keywords::Normal {});
        }
    }
  }

  KRYS_NODISCARD constexpr GridAutoFlow InitialGridAutoFlow() noexcept
  {
    return keywords::Normal {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::GridAutoFlow>
  {
    KRYS_NODISCARD computed::GridAutoFlow operator()(const specified::GridAutoFlow &) noexcept;
  };

  template <>
  struct Shape<computed::GridAutoFlow> : VariantShape
  {
  };
}
