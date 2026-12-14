#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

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

  template <size_t I>
  KRYS_NODISCARD const auto &get(const AttrParameters &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Name;
    }
    else if constexpr (I == 1)
    {
      return value.Fallback;
    }
  }

  // <attr()> = attr( <attr-name> <attr-type>? , <declaration-value>? )
  // https://drafts.csswg.org/css-values-5/#funcdef-attr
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
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::AttrParameters, 2)
