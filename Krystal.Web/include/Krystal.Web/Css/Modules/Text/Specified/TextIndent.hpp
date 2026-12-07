#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  using TextIndentLength = LengthPercentage<AllUnzoomed>;

  // <'text-indent'> = <length-percentage> && hanging? && each-line?
  // https://drafts.csswg.org/css-text-3/#propdef-text-indent
  using TextIndent =
    Variant<TextIndentLength,
            SpaceSeparatedTuple<TextIndentLength, Maybe<keywords::Hanging>, Maybe<keywords::EachLine>>>;
}

namespace krys::web::css
{
  // Instantiated in TextIndent.cpp.
  extern template struct SpecifiedType<specified::TextIndent>;
}
