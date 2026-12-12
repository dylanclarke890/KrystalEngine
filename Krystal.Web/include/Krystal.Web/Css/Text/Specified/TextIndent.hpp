#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  using TextIndentLength = LengthPercentage<All>;

  // <'text-indent'> = <length-percentage> && hanging? && each-line?
  // https://drafts.csswg.org/css-text-3/#propdef-text-indent
  struct TextIndent
  {
    Variant<TextIndentLength,
            SpaceSeparated<Tuple<TextIndentLength, Maybe<keywords::Hanging>, Maybe<keywords::EachLine>>>>
      Value;

    KRYS_FORWARD_VARIANT_FUNCTIONS(TextIndent, Value)

    KRYS_NODISCARD bool operator==(const TextIndent &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TextIndent>
  {
    KRYS_NODISCARD Maybe<specified::TextIndent> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::TextIndent)
