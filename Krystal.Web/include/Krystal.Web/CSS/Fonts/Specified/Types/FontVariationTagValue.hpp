#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/FontOpentypeTag.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  /// @brief A variation axis and its value.
  /// @grammar <variation-tag-value> = <opentype-tag> <number>
  struct FontVariationTagValue : Pair<FontOpentypeTag, Number<All>>
  {
    using Pair::Pair;

    KRYS_NODISCARD const FontOpentypeTag &Tag() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Number<All> &Value() const noexcept
    {
      return Get<1>();
    }
  };
}
