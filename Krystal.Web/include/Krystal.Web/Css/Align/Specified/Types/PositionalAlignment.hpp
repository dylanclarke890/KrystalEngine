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

  template <size_t I, typename P>
  KRYS_NODISCARD const auto &get(const PositionalAlignment<P> &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Overflow;
    }
    else if constexpr (I == 1)
    {
      return value.Position;
    }
  }

  template <typename T>
  constexpr inline bool IsPositionalAlignment = false;

  template <typename P>
  constexpr inline bool IsPositionalAlignment<PositionalAlignment<P>> = true;
}

namespace krys::web::css
{
  template <typename P>
  constexpr inline bool TreatAsTupleLike<specified::PositionalAlignment<P>> = true;
}

namespace std
{
  template <typename P>
  struct tuple_size<krys::web::css::specified::PositionalAlignment<P>> : integral_constant<size_t, 2uz>
  {
  };

  template <size_t I, typename P>
  struct tuple_element<I, krys::web::css::specified::PositionalAlignment<P>>
  {
    using type = conditional_t<I == 0uz, krys::Maybe<krys::web::css::specified::OverflowPosition>, P>;
  };
}

namespace krys::web::css::traits
{
  template <typename P>
  struct Parse<specified::PositionalAlignment<P>> : ParseParts<specified::PositionalAlignment<P>>
  {
  };

  template <typename P>
  struct Serialise<specified::PositionalAlignment<P>> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}
