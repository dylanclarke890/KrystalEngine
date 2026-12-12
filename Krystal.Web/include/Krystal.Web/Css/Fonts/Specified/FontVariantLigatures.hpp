#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <common-lig-values> = [ common-ligatures | no-common-ligatures ]
  using CommonLigValues = OneOf<keywords::CommonLigatures, keywords::NoCommonLigatures>;

  // <discretionary-lig-values> = [ discretionary-ligatures | no-discretionary-ligatures ]
  using DiscretionaryLigValues = OneOf<keywords::DiscretionaryLigatures, keywords::NoDiscretionaryLigatures>;

  // <historical-lig-values> = [ historical-ligatures | no-historical-ligatures ]
  using HistoricalLigValues = OneOf<keywords::HistoricalLigatures, keywords::NoHistoricalLigatures>;

  // <contextual-alt-values> = [ contextual | no-contextual ]
  using ContextualAltValues = OneOf<keywords::Contextual, keywords::NoContextual>;

  /// @brief `<common-lig-values> || <discretionary-lig-values> || <historical-lig-values> ||
  /// <contextual-alt-values>`.
  using FontVariantLigaturesKeywords =
    AnyOf<CommonLigValues, DiscretionaryLigValues, HistoricalLigValues, ContextualAltValues>;

  // <'font-variant-ligatures'> = normal | none | [ <common-lig-values> || <discretionary-lig-values> ||
  // <historical-lig-values> || <contextual-alt-values> ]
  // https://drafts.csswg.org/css-fonts-4/#font-variant-ligatures-prop
  struct FontVariantLigatures
  {
    Variant<keywords::Normal, keywords::None, FontVariantLigaturesKeywords> Value;

    KRYS_NODISCARD bool operator==(const FontVariantLigatures &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(FontVariantLigatures, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontVariantLigatures> : ParseParts<specified::FontVariantLigatures>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::FontVariantLigatures);
