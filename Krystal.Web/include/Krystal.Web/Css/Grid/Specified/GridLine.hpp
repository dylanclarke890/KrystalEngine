#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief A numbered line, of those with the name if there is one. The number is never known to be zero.
  struct GridLineNumber
  {
    Integer<> Number;
    Maybe<CustomIdentifier> Name;

    KRYS_NODISCARD bool operator==(const GridLineNumber &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const GridLineNumber &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Number;
    }
    else if constexpr (I == 1)
    {
      return value.Name;
    }
  }

  /// @brief A number of lines to span (left out when it's 1 and there's a name), of those with the name if
  /// there is one. One of them is set.
  struct GridLineSpan
  {
    keywords::Span Span;
    Maybe<Integer<>> Number;
    Maybe<CustomIdentifier> Name;

    KRYS_NODISCARD bool operator==(const GridLineSpan &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const GridLineSpan &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Span;
    }
    else if constexpr (I == 1)
    {
      return value.Number;
    }
    else if constexpr (I == 2)
    {
      return value.Name;
    }
  }

  // <grid-line> = auto | <custom-ident> | [ [ <integer [-∞,-1]> | <integer [1,∞]> ] && <custom-ident>? ] |
  //               [ span && [ <integer [1,∞]> || <custom-ident> ] ]
  // https://drafts.csswg.org/css-grid-2/#typedef-grid-row-start-grid-line
  using GridLine = Variant<keywords::Auto, CustomIdentifier, GridLineNumber, GridLineSpan>;
}

namespace krys::web::css
{
  template <>
  struct traits::Serialise<specified::GridLineNumber> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::GridLineSpan> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::GridLineNumber, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::GridLineSpan, 3)

namespace krys::web::css
{
  // Instantiated in GridLine.cpp.
  extern template struct SpecifiedType<specified::GridLine>;
}
