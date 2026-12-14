#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/PropertyIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <animateable-feature> = scroll-position | contents | <custom-ident>
  // https://drafts.csswg.org/css-will-change/#typedef-animateable-feature
  /// @brief An exposed property's identifier is its id.
  struct AnimateableFeature
      : OneOf<keywords::ScrollPosition, keywords::Contents, PropertyIdentifier, CustomIdentifier>
  {
    using OneOf::OneOf;
  };

  // <'will-change'> = auto | <animateable-feature>#
  // https://drafts.csswg.org/css-will-change/#propdef-will-change
  struct WillChange : OneOf<keywords::Auto, CommaSeparated<SmallList<AnimateableFeature, 0>>>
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
