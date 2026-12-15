#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/UI/Specified/Types/CursorHotSpot.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"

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
