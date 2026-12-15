#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief The attribute's name, which is lowercase in an HTML document, and the fallback string if it isn't
  /// empty.
  // FIXME: Support namespaces, <attr-type> and any fallback value.
  struct AttrParameters
  {
    CustomIdentifier Name;
    Maybe<CSSOMString> Fallback;

    KRYS_NODISCARD bool operator==(const AttrParameters &) const noexcept = default;
  };

  /// @grammar <attr()> = attr( <attr-name> <attr-type>? , <declaration-value>? )
  /// @see https://drafts.csswg.org/css-values-5/#funcdef-attr
  struct AttrFunction : Function<keywords::Attr, AttrParameters>
  {
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::AttrParameters>
  {
    KRYS_NODISCARD Maybe<specified::AttrParameters> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::AttrParameters> : SerialiseSeparated<ValueSeparator::Comma>
  {
  };

  template <>
  struct Shape<specified::AttrParameters>
      : TupleShape<&specified::AttrParameters::Name, &specified::AttrParameters::Fallback>
  {
  };
}
