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
  // <east-asian-variant-values> = jis78 | jis83 | jis90 | jis04 | simplified | traditional
  struct EastAsianVariantValues : OneOf<keywords::Jis78, keywords::Jis83, keywords::Jis90, keywords::Jis04,
                                        keywords::Simplified, keywords::Traditional>
  {
    using OneOf::OneOf;
  };

  // <east-asian-width-values> = full-width | proportional-width
  struct EastAsianWidthValues : OneOf<keywords::FullWidth, keywords::ProportionalWidth>
  {
    using OneOf::OneOf;
  };

  /// @brief `<east-asian-variant-values> || <east-asian-width-values> || ruby`.
  struct FontVariantEastAsianKeywords : AnyOf<EastAsianVariantValues, EastAsianWidthValues, keywords::Ruby>
  {
    using AnyOf::AnyOf;
  };

  // <'font-variant-east-asian'> = normal | [ <east-asian-variant-values> || <east-asian-width-values> || ruby
  // ]
  // https://drafts.csswg.org/css-fonts-4/#font-variant-east-asian-prop
  struct FontVariantEastAsian
  {
    Variant<keywords::Normal, FontVariantEastAsianKeywords> Value;

    KRYS_NODISCARD bool operator==(const FontVariantEastAsian &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(FontVariantEastAsian, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontVariantEastAsian> : ParseParts<specified::FontVariantEastAsian>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::FontVariantEastAsian);
