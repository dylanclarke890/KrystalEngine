#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/AmbiguousArea.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/SelfAmbiguousAreaKeyword.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @brief An area given by self- keywords whose axes are their order: block, then inline.
  struct SelfAmbiguousArea : Sequence<SelfAmbiguousAreaKeyword, Maybe<SelfAmbiguousAreaKeyword>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD constexpr const SelfAmbiguousAreaKeyword &First() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<SelfAmbiguousAreaKeyword> &Second() const noexcept
    {
      return Get<1>();
    }
  };
}

namespace krys::web::css::traits
{
  /// @copydoc Serialise<specified::AmbiguousArea>
  template <>
  struct Serialise<specified::SelfAmbiguousArea>
  {
    void operator()(StringBuilder &, const specified::SelfAmbiguousArea &) noexcept;
  };
}
