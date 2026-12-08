#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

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

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ListStyleType);
