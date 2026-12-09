#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <family-name> = <string> | <custom-ident>+
  /// @brief A family's name, with the identifiers of an unquoted one joined by spaces.
  // https://drafts.csswg.org/css-fonts-4/#family-name-syntax
  struct FontFamilyName
  {
    CSSOMStringAtom Value;

    KRYS_NODISCARD bool operator==(const FontFamilyName &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(FontFamilyName, Value);
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::FontFamilyName);

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontFamilyName>
  {
    KRYS_NODISCARD Maybe<specified::FontFamilyName> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::FontFamilyName>
  {
    void operator()(StringBuilder &builder, const specified::FontFamilyName &value) noexcept;
  };
}
