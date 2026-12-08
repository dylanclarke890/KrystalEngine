#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  using TextEmphasisFill = Variant<keywords::Filled, keywords::Open>;

  using TextEmphasisMark =
    Variant<keywords::Dot, keywords::Circle, keywords::DoubleCircle, keywords::Triangle, keywords::Sesame>;

  // <'text-emphasis-style'> = none | [ [ filled | open ] || [ dot | circle | double-circle | triangle |
  //                           sesame ] ] | <string>
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-style
  using TextEmphasisStyle =
    Variant<keywords::None, TextEmphasisFill, TextEmphasisMark,
            SpaceSeparated<std::tuple<TextEmphasisFill, TextEmphasisMark>>, CSSOMStringAtom>;
}
