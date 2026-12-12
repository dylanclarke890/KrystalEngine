#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // [ size | inline-size ]
  struct ContainSize : OneOf<keywords::Size, keywords::InlineSize>
  {
    using OneOf::OneOf;
  };

  /// @brief `[ size | inline-size ] || layout || style || paint`.
  struct ContainKeywords : AnyOf<ContainSize, keywords::Layout, keywords::Style, keywords::Paint>
  {
    using AnyOf::AnyOf;
  };

  // <'contain'> = none | strict | content | [ [ size | inline-size ] || layout || style || paint ]
  // https://drafts.csswg.org/css-contain-3/#contain-property
  struct Contain
  {
    Variant<keywords::None, keywords::Strict, keywords::Content, ContainKeywords> Value;

    KRYS_NODISCARD bool operator==(const Contain &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(Contain, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Contain> : ParseParts<specified::Contain>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::Contain);
