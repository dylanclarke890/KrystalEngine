#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/OverflowPosition.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include <cstddef>
#include <type_traits>

namespace krys::web::css::specified
{
  /// @brief A position keyword, with what to do if the box overflows its container: `<overflow-position>? P`,
  /// where @p P is the position grammar of the property, such as `[ normal | <self-position> ]`.
  template <typename P>
  struct PositionalAlignment
  {
    using PositionType = P;

    Maybe<OverflowPosition> Overflow;
    P Position;

    KRYS_NODISCARD bool operator==(const PositionalAlignment &) const noexcept = default;
  };

  template <typename T>
  constexpr inline bool IsPositionalAlignment = false;

  template <typename P>
  constexpr inline bool IsPositionalAlignment<PositionalAlignment<P>> = true;
}

namespace krys::web::css::traits
{
  template <typename P>
  struct Shape<specified::PositionalAlignment<P>>
      : TupleShape<&specified::PositionalAlignment<P>::Overflow, &specified::PositionalAlignment<P>::Position>
  {
  };

  template <typename P>
  struct Parse<specified::PositionalAlignment<P>> : ParseParts<specified::PositionalAlignment<P>>
  {
  };

  template <typename P>
  struct Serialise<specified::PositionalAlignment<P>> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}
