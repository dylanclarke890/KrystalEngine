#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <font-family-name> = <string> | <custom-ident>+
  /// @brief A family's name, with the identifiers of an unquoted one joined by spaces.
  /// @see https://drafts.csswg.org/css-fonts-4/#family-name-syntax
  struct FontFamilyName
  {
    CSSOMStringAtom Value;

    KRYS_NODISCARD bool operator==(const FontFamilyName &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::FontFamilyName> : TupleShape<&specified::FontFamilyName::Value>
  {
  };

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
