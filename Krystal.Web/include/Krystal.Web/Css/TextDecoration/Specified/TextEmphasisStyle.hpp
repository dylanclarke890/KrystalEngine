#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  struct TextEmphasisFill : OneOf<keywords::Filled, keywords::Open>
  {
    using OneOf::OneOf;
  };

  using TextEmphasisMark =
    Variant<keywords::Dot, keywords::Circle, keywords::DoubleCircle, keywords::Triangle, keywords::Sesame>;

  // <'text-emphasis-style'> = none | [ [ filled | open ] || [ dot | circle | double-circle | triangle |
  //                           sesame ] ] | <string>
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-style
  struct TextEmphasisStyle
  {
    Variant<keywords::None, TextEmphasisFill, TextEmphasisMark,
            SpaceSeparated<Tuple<TextEmphasisFill, TextEmphasisMark>>, CSSOMStringAtom>
      Value;

    KRYS_NODISCARD bool operator==(const TextEmphasisStyle &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(TextEmphasisStyle, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TextEmphasisStyle>
  {
    KRYS_NODISCARD Maybe<specified::TextEmphasisStyle> operator()(TokenRange &, PropertyParserState &,
                                                                  const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::TextEmphasisStyle);
