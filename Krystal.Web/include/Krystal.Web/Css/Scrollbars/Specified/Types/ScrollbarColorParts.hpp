#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  /// @brief The thumb's colour, then the track's.
  // <color>{2}
  // https://drafts.csswg.org/css-scrollbars-1/#propdef-scrollbar-color
  struct ScrollbarColorParts : Pair<Color>
  {
    using Pair::Pair;

    KRYS_NODISCARD const Color &Thumb() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Color &Track() const noexcept
    {
      return Get<1>();
    }
  };
}
