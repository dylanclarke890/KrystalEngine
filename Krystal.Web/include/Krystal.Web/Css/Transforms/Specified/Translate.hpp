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
  // <'translate'> = none | <length-percentage> [ <length-percentage> <length>? ]?
  /// @brief In its shortest form: without trailing lengths known to be zero.
  // https://drafts.csswg.org/css-transforms-2/#propdef-translate
  struct Translate
  {
    Variant<keywords::None, LengthPercentage<>, SpaceSeparated<Tuple<LengthPercentage<>, LengthPercentage<>>>,
            SpaceSeparated<Tuple<LengthPercentage<>, LengthPercentage<>, Length<>>>>
      Value;

    KRYS_FORWARD_VARIANT_FUNCTIONS(Translate, Value)

    KRYS_NODISCARD bool operator==(const Translate &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Translate>
  {
    KRYS_NODISCARD Maybe<specified::Translate> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::Translate)
