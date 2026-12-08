#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  using TextIndentLength = LengthPercentage<AllUnzoomed>;

  // <'text-indent'> = <length-percentage> && hanging? && each-line?
  // https://drafts.csswg.org/css-text-3/#propdef-text-indent
  using TextIndent = Variant<
    TextIndentLength,
    SpaceSeparated<std::tuple<TextIndentLength, Maybe<keywords::Hanging>, Maybe<keywords::EachLine>>>>;
}
