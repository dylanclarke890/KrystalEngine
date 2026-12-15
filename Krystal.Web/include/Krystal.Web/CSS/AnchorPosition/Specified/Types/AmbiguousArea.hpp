#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/Types/AmbiguousAreaKeyword.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @brief An area given by keywords whose axes are their order: block, then inline.
  struct AmbiguousArea : Sequence<AmbiguousAreaKeyword, Maybe<AmbiguousAreaKeyword>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD constexpr const AmbiguousAreaKeyword &First() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<AmbiguousAreaKeyword> &Second() const noexcept
    {
      return Get<1>();
    }
  };
}

namespace krys::web::css::traits
{
  /// @brief The shortest serialisation: a keyword given twice is left out.
  template <>
  struct Serialise<specified::AmbiguousArea>
  {
    void operator()(StringBuilder &, const specified::AmbiguousArea &) noexcept;
  };
}
