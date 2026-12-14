#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"

namespace krys::web::css::specified
{
  /// @brief The thumb's colour, then the track's.
  struct ScrollbarColorParts : Sequence<Color, Color>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const Color &Thumb() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Color &Track() const noexcept
    {
      return Get<1>();
    }
  };

  // <'scrollbar-color'> = auto | <color>{2}
  // https://drafts.csswg.org/css-scrollbars/#propdef-scrollbar-color
  struct ScrollbarColor : OneOf<keywords::Auto, ScrollbarColorParts>
  {
    using OneOf::OneOf;
  };
}
