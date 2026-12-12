#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief Alignment by the first or last baseline of the boxes; `first` is the default, so it serialises as
  /// just `baseline`.
  /// @note The grammar allows `baseline last`, but Chrome and the web platform tests reject it, so it isn't
  /// parsed.
  // <baseline-position> = [ first | last ]? && baseline
  // https://drafts.csswg.org/css-align/#typedef-baseline-position
  struct BaselinePosition
  {
    Maybe<OneOf<keywords::First, keywords::Last>> Preference;
    keywords::Baseline Baseline;

    KRYS_NODISCARD bool operator==(const BaselinePosition &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::BaselinePosition>
      : TupleShape<&specified::BaselinePosition::Preference, &specified::BaselinePosition::Baseline>
  {
  };

  template <>
  struct Parse<specified::BaselinePosition>
  {
    KRYS_NODISCARD Maybe<specified::BaselinePosition> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::BaselinePosition>
  {
    void operator()(StringBuilder &builder, const specified::BaselinePosition &value) noexcept;
  };
}
