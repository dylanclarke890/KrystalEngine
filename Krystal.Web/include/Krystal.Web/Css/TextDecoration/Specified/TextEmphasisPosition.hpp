#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AllOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'text-emphasis-position'> = [ over | under ] && [ right | left ]?
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-position
  /// @brief `text-emphasis-position`'s value: the side is kept when given.
  struct TextEmphasisPosition
      : AllOf<Variant<keywords::Over, keywords::Under>, Maybe<Variant<keywords::Right, keywords::Left>>>
  {
    using AllOf::AllOf;

    KRYS_NODISCARD const Variant<keywords::Over, keywords::Under> &Vertical() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<Variant<keywords::Right, keywords::Left>> &Horizontal() const noexcept
    {
      return Get<1>();
    }
  };
}
