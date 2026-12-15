#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/CommonLigValues.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/ContextualAltValues.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/DiscretionaryLigValues.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/FontVariantLigaturesKeywords.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/HistoricalLigValues.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-variant-ligatures'> = normal | none | [ <common-lig-values> || <discretionary-lig-values> || <historical-lig-values> || <contextual-alt-values> ]
  /// @see https://drafts.csswg.org/css-fonts-4/#font-variant-ligatures-prop
  struct FontVariantLigatures : OneOf<keywords::Normal, keywords::None, FontVariantLigaturesKeywords>
  {
    using OneOf::OneOf;
  };
}
