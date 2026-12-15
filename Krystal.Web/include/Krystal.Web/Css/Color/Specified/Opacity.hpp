#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'opacity'> = <opacity-value>
  /// @grammar <opacity-value> = <number> | <percentage>
  /// @see https://drafts.csswg.org/css-color-4/#propdef-opacity
  /// @brief A percentage that isn't a calc() is parsed as the number it equals.
  struct Opacity : NumberOrPercentage<>
  {
    using NumberOrPercentage<>::NumberOrPercentage;

    KRYS_NODISCARD bool operator==(const Opacity &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Opacity>
  {
    KRYS_NODISCARD Maybe<specified::Opacity> operator()(TokenRange &, PropertyParserState &,
                                                        const NumberParsingOptions &) noexcept;
  };
}
