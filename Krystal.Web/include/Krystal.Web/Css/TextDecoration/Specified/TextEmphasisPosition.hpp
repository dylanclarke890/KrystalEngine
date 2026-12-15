#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/Types/TextEmphasisPositionSide.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/Types/TextEmphasisPositionVertical.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AllOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-emphasis-position'> = [ over | under ] && [ right | left ]?
  /// @see https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-position
  // FIXME: Support css-text-decor-4's text-emphasis-skip.
  /// @brief `text-emphasis-position`'s value: the side is kept when given.
  struct TextEmphasisPosition : AllOf<TextEmphasisPositionVertical, Maybe<TextEmphasisPositionSide>>
  {
    using AllOf::AllOf;

    KRYS_NODISCARD const TextEmphasisPositionVertical &Vertical() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<TextEmphasisPositionSide> &Horizontal() const noexcept
    {
      return Get<1>();
    }
  };
}
