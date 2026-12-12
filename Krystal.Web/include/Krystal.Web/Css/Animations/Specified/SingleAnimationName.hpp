#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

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
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SingleAnimationName>
  {
    KRYS_NODISCARD Maybe<specified::SingleAnimationName> operator()(TokenRange &, PropertyParserState &,
                                                                    const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleAnimationName);
