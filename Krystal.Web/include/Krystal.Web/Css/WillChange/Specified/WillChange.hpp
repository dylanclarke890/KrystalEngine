#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/PropertyIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"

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
    Variant<keywords::Auto, CommaSeparatedList<AnimateableFeature>> Value;

    KRYS_NODISCARD bool operator==(const WillChange &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(WillChange, Value);
}

namespace krys::web::css
{
  // Instantiated in WillChange.cpp.
  extern template struct SpecifiedType<specified::WillChange>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::WillChange);
