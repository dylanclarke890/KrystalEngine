#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/LegacyAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/SelfPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief The `justify-self` of a box's children that don't set their own.
  // <'justify-items'> = normal | stretch | <baseline-position>
  //                     | <overflow-position>? [ <self-position> | left | right ]
  //                     | legacy | legacy && [ left | right | center ]
  // https://drafts.csswg.org/css-align/#propdef-justify-items
  // The legacy alternatives are before the position, as `center legacy` starts with one, and the one with a
  // position is before `legacy` on its own, which `legacy left` starts with.
  struct JustifyItems
      : OneOf<keywords::Normal, keywords::Stretch, BaselinePosition, LegacyAlignment, keywords::Legacy,
              PositionalAlignment<OneOf<SelfPosition, keywords::Left, keywords::Right>>>
  {
    using OneOf::OneOf;
  };
}
