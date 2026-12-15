#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/EastAsianVariantValues.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/EastAsianWidthValues.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/FontVariantEastAsianKeywords.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-variant-east-asian'> = normal | [ <east-asian-variant-values> || <east-asian-width-values> || ruby ]
  /// @see https://drafts.csswg.org/css-fonts-4/#font-variant-east-asian-prop
  struct FontVariantEastAsian : OneOf<keywords::Normal, FontVariantEastAsianKeywords>
  {
    using OneOf::OneOf;
  };
}
