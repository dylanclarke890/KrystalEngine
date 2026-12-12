#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'rotate'> = none | <angle> | [ x | y | z | <number>{3} ] && <angle>
  /// @brief In its shortest form: a rotation around `z` is the angle alone, and around one axis is its
  /// keyword.
  // https://drafts.csswg.org/css-transforms-2/#propdef-rotate
  struct Rotate
  {
    Variant<keywords::None, Angle<>, SpaceSeparated<Tuple<keywords::X, Angle<>>>,
            SpaceSeparated<Tuple<keywords::Y, Angle<>>>,
            SpaceSeparated<Tuple<Number<>, Number<>, Number<>, Angle<>>>>
      Value;

    KRYS_FORWARD_VARIANT_FUNCTIONS(Rotate, Value)

    KRYS_NODISCARD bool operator==(const Rotate &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Rotate>
  {
    KRYS_NODISCARD Maybe<specified::Rotate> operator()(TokenRange &, PropertyParserState &,
                                                       const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::Rotate)
