#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Identifiers/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief The <counter-style> is its name, a predefined style's lowercased.
  // FIXME: Hold symbols() once <counter-style> supports it.
  /// @grammar <'list-style-type'> = <counter-style> | <string> | none
  /// @see https://drafts.csswg.org/css-lists-3/#propdef-list-style-type
  struct ListStyleType : OneOf<keywords::None, CustomIdentifier, CSSOMStringAtom>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ListStyleType>
  {
    KRYS_NODISCARD Maybe<specified::ListStyleType> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };
}
