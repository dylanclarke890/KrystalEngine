#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontOpentypeTag.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief A variation axis and its value.
  // <variation-tag-value> = <opentype-tag> <number>
  struct FontVariationTagValue
  {
    FontOpentypeTag Tag;
    Number<All> Value;

    KRYS_NODISCARD bool operator==(const FontVariationTagValue &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const FontVariationTagValue &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Tag;
    }
    else if constexpr (I == 1)
    {
      return value.Value;
    }
  }

  // <'font-variation-settings'> = normal | [ <opentype-tag> <number> ]#
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-variation-settings
  using FontVariationSettings =
    Variant<keywords::Normal, CommaSeparated<SmallList<FontVariationTagValue, 0>>>;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontVariationTagValue> : ParseParts<specified::FontVariationTagValue>
  {
  };

  template <>
  struct Serialise<specified::FontVariationTagValue> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FontVariationTagValue, 2)
