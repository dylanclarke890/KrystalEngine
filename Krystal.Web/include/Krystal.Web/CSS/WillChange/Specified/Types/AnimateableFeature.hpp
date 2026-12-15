#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/PropertyIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <animateable-feature> = scroll-position | contents | <custom-ident>
  /// @see https://drafts.csswg.org/css-will-change-1/#typedef-animateable-feature
  /// @brief An exposed property's identifier is its id.
  struct AnimateableFeature
      : OneOf<keywords::ScrollPosition, keywords::Contents, PropertyIdentifier, CustomIdentifier>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  /// @brief A property's name, which excludes `will-change` itself and the CSS-wide keywords, `none`, `all`
  /// and `auto`.
  template <>
  struct Parse<specified::AnimateableFeature>
  {
    KRYS_NODISCARD Maybe<specified::AnimateableFeature> operator()(TokenRange &, PropertyParserState &,
                                                                   const NumberParsingOptions &) noexcept;
  };
}
