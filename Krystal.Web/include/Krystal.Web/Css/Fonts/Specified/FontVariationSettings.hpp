#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontOpentypeTag.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief A variation axis and its value.
  // <variation-tag-value> = <opentype-tag> <number>
  struct FontVariationTagValue : Sequence<FontOpentypeTag, Number<All>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const FontOpentypeTag &Tag() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Number<All> &Value() const noexcept
    {
      return Get<1>();
    }
  };

  // <'font-variation-settings'> = normal | [ <opentype-tag> <number> ]#
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-variation-settings
  using FontVariationSettings =
    Variant<keywords::Normal, CommaSeparated<SmallList<FontVariationTagValue, 0>>>;
}
