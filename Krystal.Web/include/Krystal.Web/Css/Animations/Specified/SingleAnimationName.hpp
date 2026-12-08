#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <single-animation-name> = none | <keyframes-name>, where <keyframes-name> = <custom-ident> | <string>
  // https://drafts.csswg.org/css-animations-1/#typedef-single-animation-name
  struct SingleAnimationName
  {
    Variant<keywords::None, CustomIdentifier, CSSOMStringAtom> Value;

    KRYS_NODISCARD bool operator==(const SingleAnimationName &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SingleAnimationName, Value);
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationName> = true;

  // Instantiated in SingleAnimationName.cpp.
  extern template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationName>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleAnimationName);
