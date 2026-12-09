#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <opacity-value> = <number> | <percentage>
  // https://drafts.csswg.org/css-color-4/#typedef-opacity-opacity-value
  /// @brief A percentage that isn't a calc() is parsed as the number it equals.
  struct OpacityValue : NumberOrPercentage<>
  {
    using NumberOrPercentage<>::NumberOrPercentage;

    KRYS_NODISCARD bool operator==(const OpacityValue &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::OpacityValue>
  {
    KRYS_NODISCARD Maybe<specified::OpacityValue> operator()(TokenRange &, PropertyParserState &,
                                                             const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::OpacityValue)
