#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/LegacyAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/SelfPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief The `justify-self` of a box's children that don't set their own.
  // <'justify-items'> = normal | stretch | <baseline-position>
  //                     | <overflow-position>? [ <self-position> | left | right ]
  //                     | legacy | legacy && [ left | right | center ]
  // https://drafts.csswg.org/css-align/#propdef-justify-items
  struct JustifyItems
  {
    // The legacy alternatives are before the position, as `center legacy` starts with one, and the one with a
    // position is before `legacy` on its own, which `legacy left` starts with.
    Variant<keywords::Normal, keywords::Stretch, BaselinePosition, LegacyAlignment, keywords::Legacy,
            PositionalAlignment<Variant<SelfPosition, keywords::Left, keywords::Right>>>
      Value;

    KRYS_NODISCARD bool operator==(const JustifyItems &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(JustifyItems, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::JustifyItems> : ParseParts<specified::JustifyItems>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::JustifyItems);
