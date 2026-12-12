#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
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
    Maybe<Variant<keywords::First, keywords::Last>> Preference;
    keywords::Baseline Baseline;

    KRYS_NODISCARD bool operator==(const BaselinePosition &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const BaselinePosition &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Preference;
    }
    else if constexpr (I == 1)
    {
      return value.Baseline;
    }
  }
}

namespace krys::web::css::traits
{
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

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::BaselinePosition, 2)
