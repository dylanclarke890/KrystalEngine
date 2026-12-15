#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @brief Alignment by the first or last baseline of the boxes; `first` is the default, so it serialises as
  /// just `baseline`.
  /// @note The grammar is `&&`, allowing `baseline last`, but Chrome and the web platform tests reject it, so
  /// it's a sequence.
  /// @grammar <baseline-position> = [ first | last ]? && baseline
  /// @see https://drafts.csswg.org/css-align/#typedef-baseline-position
  struct BaselinePosition : Sequence<Maybe<OneOf<keywords::First, keywords::Last>>, keywords::Baseline>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD constexpr const Maybe<OneOf<keywords::First, keywords::Last>> &Preference() const noexcept
    {
      return Get<0>();
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::BaselinePosition>
  {
    void operator()(StringBuilder &builder, const specified::BaselinePosition &value) noexcept;
  };
}
