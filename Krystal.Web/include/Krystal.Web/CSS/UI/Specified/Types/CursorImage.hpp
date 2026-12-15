#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/CSS/UI/Specified/Types/CursorHotSpot.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/Sequence.hpp"

namespace krys::web::css::specified
{
  /// @grammar <cursor-image> = [ <url> | <url-set> ] <number>{2}?
  /// @see https://drafts.csswg.org/css-ui-4/#typedef-cursor-cursor-image
  struct CursorImage : Sequence<Image, Maybe<SpaceSeparated<CursorHotSpot>>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const Image &Source() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<SpaceSeparated<CursorHotSpot>> &HotSpot() const noexcept
    {
      return Get<1>();
    }
  };
}
