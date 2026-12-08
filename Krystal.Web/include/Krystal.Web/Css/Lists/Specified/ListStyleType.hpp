#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief The <counter-style> is its name, a predefined style's lowercased.
  // FIXME: Hold symbols() once <counter-style> supports it.
  // <'list-style-type'> = <counter-style> | <string> | none
  // https://drafts.csswg.org/css-lists-3/#propdef-list-style-type
  struct ListStyleType
  {
    Variant<keywords::None, CustomIdentifier, CSSOMStringAtom> Value;

    KRYS_NODISCARD bool operator==(const ListStyleType &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ListStyleType, Value);
}

namespace krys::web::css
{
  // Instantiated in ListStyleType.cpp.
  extern template struct SpecifiedType<specified::ListStyleType>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ListStyleType);
