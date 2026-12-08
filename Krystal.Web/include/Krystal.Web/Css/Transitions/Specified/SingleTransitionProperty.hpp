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
  /// @brief A known property is its id; an unknown one, its identifier.
  // <single-transition-property> = all | <custom-ident>, and the transition shorthand's `none`
  // https://drafts.csswg.org/css-transitions-1/#single-transition-property
  struct SingleTransitionProperty
  {
    Variant<keywords::All, keywords::None, PropertyIdentifier, CustomIdentifier> Value;

    KRYS_NODISCARD bool operator==(const SingleTransitionProperty &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SingleTransitionProperty, Value);
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleTransitionProperty> = true;

  // Instantiated in SingleTransitionProperty.cpp.
  extern template struct SpecifiedType<CommaSeparatedList<specified::SingleTransitionProperty>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleTransitionProperty);
