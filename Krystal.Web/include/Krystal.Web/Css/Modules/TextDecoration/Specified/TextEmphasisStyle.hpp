#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  using TextEmphasisFill = Variant<keywords::Filled, keywords::Open>;

  using TextEmphasisMark =
    Variant<keywords::Dot, keywords::Circle, keywords::DoubleCircle, keywords::Triangle, keywords::Sesame>;

  // <'text-emphasis-style'> = none | [ [ filled | open ] || [ dot | circle | double-circle | triangle |
  //                           sesame ] ] | <string>
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-style
  using TextEmphasisStyle = Variant<keywords::None, TextEmphasisFill, TextEmphasisMark,
                                    SpaceSeparatedTuple<TextEmphasisFill, TextEmphasisMark>, CSSOMStringAtom>;
}

namespace krys::web::css
{
  // Instantiated in TextEmphasisStyle.cpp.
  extern template struct SpecifiedType<specified::TextEmphasisStyle>;
}
