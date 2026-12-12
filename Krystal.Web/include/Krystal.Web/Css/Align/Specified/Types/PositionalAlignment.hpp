#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/OverflowPosition.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"

namespace krys::web::css::specified
{
  /// @brief A position keyword, with what to do if the box overflows its container: `<overflow-position>? P`,
  /// where @p P is the position grammar of the property, such as `[ normal | <self-position> ]`.
  template <typename P>
  struct PositionalAlignment : Sequence<Maybe<OverflowPosition>, P>
  {
    using Sequence<Maybe<OverflowPosition>, P>::Sequence;

    using PositionType = P;

    KRYS_NODISCARD constexpr const Maybe<OverflowPosition> &Overflow() const noexcept
    {
      return this->template Get<0>();
    }

    KRYS_NODISCARD constexpr const P &Position() const noexcept
    {
      return this->template Get<1>();
    }
  };

  /// @brief Whether @p T is a `PositionalAlignment`, or a strong type derived from one.
  template <typename T>
  constexpr inline bool IsPositionalAlignment = DerivedFromSpecializationOf<T, PositionalAlignment>;
}
