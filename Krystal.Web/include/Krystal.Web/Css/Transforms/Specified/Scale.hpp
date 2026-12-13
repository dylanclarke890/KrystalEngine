#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'scale'> = none | [ <number> | <percentage> ]{1,3}
  /// @brief In its shortest form: without a z of 1, or a y that's the same as the x.
  // https://drafts.csswg.org/css-transforms-2/#propdef-scale
  struct Scale
  {
    Variant<keywords::None, ScaleFactor, SpaceSeparated<Tuple<ScaleFactor, ScaleFactor>>,
            SpaceSeparated<Tuple<ScaleFactor, ScaleFactor, ScaleFactor>>>
      Value;

    KRYS_FORWARD_VARIANT_FUNCTIONS(Scale, Value)

    KRYS_NODISCARD bool operator==(const Scale &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Scale>
  {
    KRYS_NODISCARD Maybe<specified::Scale> operator()(TokenRange &, PropertyParserState &,
                                                      const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::Scale)
