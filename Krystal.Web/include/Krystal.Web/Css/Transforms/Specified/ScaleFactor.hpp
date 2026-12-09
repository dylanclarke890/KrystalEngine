#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <number> | <percentage>
  /// @brief A scale along an axis, a percentage being its hundredth. One that isn't a calc() is parsed as the
  /// number.
  struct ScaleFactor : NumberOrPercentage<>
  {
    using NumberOrPercentage<>::NumberOrPercentage;

    KRYS_NODISCARD bool operator==(const ScaleFactor &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ScaleFactor>
  {
    KRYS_NODISCARD Maybe<specified::ScaleFactor> operator()(TokenRange &, PropertyParserState &,
                                                            const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::ScaleFactor)
