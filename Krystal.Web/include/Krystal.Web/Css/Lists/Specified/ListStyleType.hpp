#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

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

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ListStyleType>
  {
    KRYS_NODISCARD Maybe<specified::ListStyleType> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ListStyleType);
