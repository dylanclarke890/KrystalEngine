#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // [ under | from-font ]
  struct TextUnderlinePositionVertical : OneOf<keywords::Under, keywords::FromFont>
  {
    using OneOf::OneOf;
  };

  // [ left | right ]
  struct TextUnderlinePositionSide : OneOf<keywords::Left, keywords::Right>
  {
    using OneOf::OneOf;
  };

  /// @brief `[ under | from-font ] || [ left | right ]`.
  struct TextUnderlinePositionKeywords : AnyOf<TextUnderlinePositionVertical, TextUnderlinePositionSide>
  {
    using AnyOf::AnyOf;
  };

  // <'text-underline-position'> = auto | [ [ under | from-font ] || [ left | right ] ]
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-underline-position
  struct TextUnderlinePosition : OneOf<keywords::Auto, TextUnderlinePositionKeywords>
  {
    using OneOf::OneOf;
  };
}
