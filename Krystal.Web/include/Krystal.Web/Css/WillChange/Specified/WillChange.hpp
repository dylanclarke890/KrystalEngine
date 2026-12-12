#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/PropertyIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <animateable-feature> = scroll-position | contents | <custom-ident>
  // https://drafts.csswg.org/css-will-change/#typedef-animateable-feature
  /// @brief An exposed property's identifier is its id.
  using AnimateableFeature =
    Variant<keywords::ScrollPosition, keywords::Contents, PropertyIdentifier, CustomIdentifier>;

  // <'will-change'> = auto | <animateable-feature>#
  // https://drafts.csswg.org/css-will-change/#propdef-will-change
  struct WillChange
  {
    Variant<keywords::Auto, CommaSeparated<SmallList<AnimateableFeature, 0>>> Value;

    KRYS_NODISCARD bool operator==(const WillChange &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(WillChange, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::WillChange>
  {
    KRYS_NODISCARD Maybe<specified::WillChange> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::WillChange);
